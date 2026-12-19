"""Translate SHC assembly for the Dreamcast GCC build.

The SDK declares assembler macros in C headers. Preprocess with the target
compiler so the C declarations and assembler see the same feature switches.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from pathlib import Path


# SDK macro arguments are names, integers, registers or labels.
PARAMETER = re.compile(r'\\(\w+)')


def expand(lines, flags=()):
    """Expand asmsh blocks using the same numeric defines as GCC."""
    macros = {}
    # Only the PAL selector omits the unsigned MSL helpers.
    defines = {'SIGNED_ONLY': 0, 'SHINE_SCENERY': 0}
    for flag in flags:
        if match := re.fullmatch(r'-D(\w+)(?:=(\d+))?', str(flag)):
            defines[match[1]] = int(match[2] or 1)
    ends = {'.MACRO': '.ENDM', '.AREPEAT': '.AENDR', '.AIF': '.AENDI'}

    def emit(rows, stack):
        rows = iter(rows)
        for line in rows:
            words = line.partition(';')[0].split(None, 1)
            if not words:
                yield line
                continue
            op = words[0]
            args = words[1].strip() if len(words) > 1 else ''
            if op.upper() in ends:
                end = ends[op.upper()]
                body = []
                depth = 1
                for row in rows:
                    directive = row.partition(';')[0].strip().upper()
                    if directive.split()[:1] == [op.upper()]:
                        depth += 1
                    elif directive == end:
                        depth -= 1
                        if not depth:
                            break
                    body.append(row)
                else:
                    raise ValueError(f'missing {end} for {line.strip()}')
                if end == '.AENDI':
                    match = re.fullmatch(r'(\w+)\s+EQ\s+(\d+)', args, re.I)
                    if not match or match[1] not in defines:
                        raise ValueError(f'unsupported assembly condition: {args}')
                    if defines[match[1]] == int(match[2]):
                        yield from emit(body, stack)
                elif end == '.ENDM':
                    if not args:
                        raise ValueError('missing macro name')
                    name, *rest = args.split(None, 1)
                    params = [p.strip() for p in rest[0].split(',')] if rest else []
                    if not all(re.fullmatch(r'\w+', p) for p in params):
                        raise ValueError(f'invalid parameters in {line.strip()}')
                    if name in macros or len(set(params)) != len(params):
                        raise ValueError(f'duplicate macro or parameter in {line.strip()}')
                    macros[name] = params, body
                else:
                    if not args.isdecimal() or int(args) > 65535:
                        raise ValueError(f'invalid repeat count: {args}')
                    for _ in range(int(args)):
                        yield from emit(body, stack)
            elif op in macros:
                if op in stack:
                    raise ValueError(f'recursive assembly macro: {op}')
                params, body = macros[op]
                values = [arg.strip() for arg in args.split(',')] if args else []
                if len(params) != len(values) or not all(values):
                    raise ValueError(f'{op} expects {len(params)} arguments: {args}')
                operands = dict(zip(params, values))

                def substitute(match):
                    name = match[1]
                    if name not in operands:
                        raise ValueError(f'unknown parameter {name} in {op}')
                    return operands[name]

                def replace(row):
                    code, separator, comment = row.partition(';')
                    return PARAMETER.sub(substitute, code) + separator + comment

                yield from emit([replace(row) for row in body], stack + [op])
            elif op.upper() in ends.values():
                raise ValueError(f'unexpected {op}')
            else:
                yield line

    return list(emit(lines, []))


INLINE = re.compile(r'#pragma\s+inline_asm\s*\(\s*(\w+)(?:\(size=\d+\))?\s*\)')
FUNCTION = re.compile(r'(?P<specifiers>[\w\s*]+?)\b(?P<name>\w+)\s*\([^{};]*\)\s*')
SECTION = re.compile(r'\s*\.SECTION\s+\w+\s*,\s*(CODE|DATA)\b', re.I)
MARKER = re.compile(r'#\s+\d+\s+".*"')


def check_directives(body):
    """Reject partial function bodies instead of moving their code to file scope."""
    macro = False
    for line in body:
        words = line.partition(';')[0].split()
        if not words:
            continue
        op = words[0].upper()
        if macro:
            macro = op != '.ENDM'
        elif op == '.MACRO':
            macro = True
        elif op not in ('.ALIGN', '.IMPORT'):
            raise ValueError(f'expected file-scope directives or a whole function: {line}')


def bodies(text):
    """Leave function declarations in C and collect the corresponding SHC text."""
    lines = text.removesuffix('\n').split('\n')
    asm, names, private = [], [], []
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        inline = INLINE.fullmatch(line)
        if not inline and line != '#pragma asm':
            if line.startswith(('#pragma inline_asm', '#pragma endasm')):
                raise ValueError(f'unexpected {line}')
            i += 1
            continue
        if inline:
            opening = i + 1
            while opening < len(lines) and lines[opening].strip() != '{':
                opening += 1
            start = opening + 1
            stop = '}'
        else:
            # A #pragma asm block can be a whole function or file-scope
            # macro definitions, imports and alignment directives.
            opening = i - 1
            while opening >= 0 and not lines[opening].strip():
                opening -= 1
            if opening < 0 or lines[opening].strip() != '{':
                opening = None
            start = i + 1
            stop = '#pragma endasm'
        end = start
        while end < len(lines) and lines[end].strip() != stop:
            end += 1
        if end >= len(lines):
            raise ValueError(f'missing {stop} after {line}')
        body = [row for row in lines[start:end] if not MARKER.match(row)]
        for row in body:
            if row.lstrip().startswith('#') or re.match(r'\s*\.END\b', row, re.I):
                raise ValueError(f'unsupported directive inside {line}: {row}')
        if opening is None:
            check_directives(body)
            asm.extend(body)
        else:
            first = i + 1 if inline else opening - 1
            if not inline:
                while first > 0 and not any(x in lines[first - 1] for x in ';{}#'):
                    first -= 1
                while first < opening and not lines[first].strip():
                    first += 1
                end += 1
                while end < len(lines) and not lines[end].strip():
                    end += 1
                if end >= len(lines) or lines[end].strip() != '}':
                    raise ValueError('assembly block must form the whole function')
            header = ' '.join(lines[first:opening]).strip()
            match = FUNCTION.fullmatch(header)
            if not match or (inline and match['name'] != inline[1]):
                raise ValueError(f'{line} has no matching definition: {header}')
            name = match['name']
            if name in names:
                raise ValueError(f'duplicate assembly definition: {name}')
            names.append(name)
            if re.search(r'\bstatic\b', match['specifiers']):
                private.append(name)
            else:
                asm.append(f'        .EXPORT     _{name}')
            # A body may first reserve storage and then select its code section.
            label = 0
            code = True
            leading = True
            for n, row in enumerate(body):
                if section := SECTION.match(row):
                    code = section[1].upper() == 'CODE'
                    if leading and code:
                        label = n + 1
                elif code and row.partition(';')[0].strip() and not re.match(r'\s*\.(?:IMPORT|ALIGN)\b', row, re.I):
                    leading = False
            if not code:
                raise ValueError(f'{name} ends in a data section')
            asm.extend(body[:label])
            asm.append(f'_{name}:')
            asm.extend(body[label:])
            # SHC emits this return even when the body returns on its own.
            asm.extend(['        .ALIGN      4', '        RTS', '        NOP'])
            lines[opening] = ';'
        for j in range(i, end + 1):
            if opening is None or j < first or j > opening:
                lines[j] = ''
        i = end + 1

    c = '\n'.join(lines) + '\n'
    # The assembler keeps private labels local. Tell C to expect their
    # definitions outside the C part of this translation unit.
    if private:
        c = external_declarations(c, private)
    return c, asm, names


def external_declarations(text, private):
    """Give only the assembly entries in a shared prototype external linkage."""
    def replace(match):
        specifiers, items, ending = match.groups()
        public = re.sub(r'\bstatic\b', 'extern', specifiers)
        if public == specifiers:
            return match[0]
        # Commas in parameter lists belong to the current declarator.
        parts = []
        start = depth = 0
        for i, char in enumerate(items):
            if char == '(':
                depth += 1
            elif char == ')':
                depth -= 1
            elif char == ',' and not depth:
                parts.append(items[start:i].strip())
                start = i + 1
        parts.append(items[start:])
        updated = []
        changed = False
        for part in parts:
            name = re.match(r'\s*[*\s]*(\w+)\s*\(', part)
            prefix = public if name and name[1] in private else specifiers
            changed |= prefix != specifiers
            updated.append(prefix + part.lstrip())
        if not changed:
            return match[0]
        return '; '.join(updated) + ending

    return re.sub(r'^([ \t]*[\w\s]+?)((?:\*\s*)*\b\w+\s*\([^{};]*\)(?:\s*,\s*[\w\s*,]+)?)(\s*;)',
                  replace, text, flags=re.M)


def gcc_environment():
    """Keep workstation include paths out of the freestanding build."""
    env = os.environ.copy()
    for key in ('CPATH', 'C_INCLUDE_PATH'):
        env.pop(key, None)
    return env


def preprocess(command):
    """Keep preprocessing diagnostics except for asmsh's unmatched apostrophes."""
    # GCC treats H'FF, F'0.5 and apostrophes in assembler comments as
    # unterminated C character literals. Even with -Werror, -E emits the text.
    version = subprocess.run([command[0], '--version'], capture_output=True, text=True)
    no_caret = '-fno-caret-diagnostics' if 'clang' in version.stdout.lower() else '-fno-diagnostics-show-caret'
    result = subprocess.run([*command, no_caret, '-fdiagnostics-color=never'],
                            capture_output=True, env={**gcc_environment(), 'LC_ALL': 'C'})
    if result.stderr:
        messages = [line for line in result.stderr.splitlines()
                    if not line.startswith((b'In file included from ', b'                 from ',
                                            b'cc1: all warnings being treated as errors'))
                    and not re.fullmatch(rb'\d+ warnings? generated\.', line)]
        # GCC also diagnoses literals in inactive branches. Inspect the line
        # it reported, even when that line has disappeared from the output.
        files = {}

        def asm_quote(line):
            match = re.fullmatch(rb"(.+):(\d+):\d+: (?:warning|error): "
                                 rb"missing terminating ' character(?: \[[^\]]+\])?", line)
            if not match:
                return False
            path = Path(os.fsdecode(match[1]))
            if path not in files:
                if not path.is_file():
                    return False
                files[path] = path.read_bytes().split(b'\n')
            row = int(match[2]) - 1
            return (0 <= row < len(files[path])
                    and re.search(rb"\b[HF]'|;.*'", files[path][row], re.I))

        if result.returncode in (0, 1) and messages and all(map(asm_quote, messages)):
            return result.stdout
        sys.stderr.buffer.write(result.stderr)
    result.check_returncode()
    return result.stdout


def split(source: Path, out: Path, shckit: Path, *, gcc='sh-elf-gcc', flags=(), depfile=None) -> Path:
    """Return a GNU .s for standalone assembly or a preprocessed .i for mixed C.

    Use a separate output directory for each live unit. Keep inline.s there
    until the returned .i has been assembled.
    """
    text = out/'inline.src'
    translated = out/'inline.s'
    result = out/'unit.i'
    targets = [text, translated, result]
    if depfile:
        targets.append(Path(depfile))
    original = source.resolve()
    if any(path.resolve() == original or (path.exists() and source.samefile(path)) for path in targets):
        raise ValueError('assembly output would replace its source')
    out.mkdir(exist_ok=True, parents=True)
    standalone = source.suffix == '.src'
    if standalone:
        asm = source.read_text().splitlines()
    else:
        deps = ['-MD', '-MF', depfile, '-MT', 'unit.o'] if depfile else []
        data = preprocess([gcc, *flags, '-E', *deps, source])
        c, asm, names = bodies(data.decode('latin-1'))
    if asm:
        text.write_text(''.join(row + '\n' for row in expand(asm, flags)))
        subprocess.run([shckit, 'translate', '-o', translated, text], check=True)
        if standalone:
            return translated
        # The translated file selects its own sections. Restore GCC's section
        # after it and bind each assembly entry to the declared C function.
        include = '.pushsection .text\n.include ' + json.dumps(str(translated.resolve())) + '\n.popsection'
        operands = ', '.join(f'":"({name})' for name in names)
        c += f'__asm__({json.dumps(include.replace("%", "%%"))} : : {operands});\n'
    elif standalone:
        raise ValueError(f'empty assembly source: {source}')
    result.write_bytes(c.encode('latin-1'))
    return result
