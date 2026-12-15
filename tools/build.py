"""Compile, link and compare Dreamcast programs against the selected release."""
from __future__ import annotations

import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from hashlib import sha256
import json
from pathlib import Path
import re
import shutil
import sys

import content
import disc
import native
import rof
import rswap
import sh_elf


def lines(file):
    for line in file.read_text().splitlines():
        fields = line.partition('#')[0].split()
        if fields:
            yield fields


def unique(mapping, key, value):
    if key in mapping:
        raise ValueError(f'duplicate definition of {key}')
    mapping[key] = value


@dataclass
class Image:
    file: str
    base: int
    ranges: list
    units: dict
    symbols: dict
    zero_fill: tuple | None = None
    fill: int = 0
    aliases: dict = field(default_factory=dict)


def unit_map(path):
    units = {}
    for src, *sections in lines(path):
        starts = {}
        for field in sections:
            name, value = field.split('=')
            unique(starts, name, int(value, 16))
        unique(units, native.local_source(Path(src)), starts)
    return units


def program_defines(program):
    region = disc.RELEASE.region
    if region == 'us':
        return ()
    defines = ('JGR_' + region.upper(),)
    if program == 'JET_PAL.BIN':
        return defines + ('JGR_PAL50',)
    if region == 'eu' and program == disc.BOOT:
        return defines + ('JGR_SELECTOR',)
    return defines


def images(only=None):
    config = disc.RELEASE.directory('config')
    result = {}
    for filename, base, *ranges in lines(config/'images.txt'):
        if only and filename != only:
            continue
        stem = config / Path(filename).stem
        units, symbols, aliases = {}, {}, {}
        if stem.with_suffix('.units').is_file():
            units = unit_map(stem.with_suffix('.units'))
            for value, name in lines(stem.with_suffix('.symbols')):
                if value.startswith('='):
                    unique(aliases, name, value[1:])
                else:
                    unique(symbols, name, int(value, 16))
        options = {}
        while ranges and '=' in ranges[-1]:
            key, value = ranges.pop().split('=')
            if key == 'bss' and re.fullmatch('[^,]+,[^,]+', value):
                unique(options, key, tuple(value.split(',')))
            elif key == 'fill' and re.fullmatch('[0-9a-fA-F]{2}', value):
                unique(options, key, int(value, 16))
            else:
                raise ValueError(f'{filename}: invalid image option {key}={value}')
        spans = [tuple(int(i, 16) for i in r.split('-')) for r in ranges]
        image = Image(filename, int(base, 16), spans, units, symbols,
                      options.get('bss'), options.get('fill', 0), aliases)
        unique(result, filename, image)
    if only and only not in disc.DIGESTS:
        raise ValueError(f'unknown image {only}')
    if result.keys() != ({only} if only else disc.DIGESTS.keys()):
        raise ValueError('program inventory differs from SHA256SUMS')
    return result.values()


def fingerprint(paths):
    h = sha256()
    for p in sorted(paths):
        h.update(str(p).encode() + b'\0' + sha256(p.read_bytes()).digest())
    return h.digest()


def codewarrior_key():
    cw = fingerprint([Path(native.__file__), native.WIBO, native.CW/'mwccwrap.exe',
                      native.CW/'PluginLib3.dll', native.PLUGIN, native.MWSHC])
    if sha256(native.PLUGIN.read_bytes()).hexdigest() != 'd13af14874c00286f2cea6c646b1ec15b6ea36dc4c004aedd9c8d93c9f3ad76c':
        raise ValueError('expected the Katana R9 SH compiler plugin')
    if sha256(native.MWSHC.read_bytes()).hexdigest() != '23fd6265e00e054e7746c58859f02d841dbcbc73d7310d524e55bab5c5a0c0f3':
        raise ValueError('expected the Katana R11b SH command-line compiler')
    return cw


def tool_keys():
    shc = fingerprint([Path(native.__file__), native.WIBO, *native.R11.glob('shc*.exe'),
                       *native.R13.glob('shc*.exe'), *native.R32.glob('shc*.exe'), native.R32/'asmsh.exe'])
    keys = {'sdk': shc + fingerprint(p for p in Path('sdk').rglob('*') if p.suffix in ('.h', '.inc'))}
    keys['src'] = codewarrior_key()
    keys['src_shc'] = shc
    keys['asmsh'] = shc
    return keys


def is_shc_sections(sections):
    return any(key.startswith(('PSG', 'CSG', 'DSG', 'BSG')) for key in sections)


_SHC_GAME_UNITS = None


def shc_game_units():
    global _SHC_GAME_UNITS
    if _SHC_GAME_UNITS is None:
        units = set()
        for image in images():
            for src, sections in image.units.items():
                if src.parts[0] == 'src' and is_shc_sections(sections):
                    units.add(src)
        _SHC_GAME_UNITS = frozenset(units)
    return _SHC_GAME_UNITS


def compilation_tree(source, sections=None):
    if source.suffix == '.src':
        return 'asmsh'
    if source.parts[0] == 'sdk':
        return 'sdk'
    if source.parts[0] == 'src':
        shc = is_shc_sections(sections) if sections is not None else source in shc_game_units()
        return 'src_shc' if shc else 'src'
    return '/'.join(source.parts[:2])


def unit_inputs(source, tree):
    """Follow SDK includes, including implementations pulled in by headers."""
    if source.suffix == '.s':
        return {source, native.MWASM}
    if source.suffix != '.c':
        return {source}
    root = Path(tree)
    return native.include_inputs(source, [root/'include', root, root/'shinobi', root/'sofdec'], [root])


def game_inputs(source, root=Path('src'), generated=None):
    """Track nested includes for both game compilers."""
    generated = generated or native.GENERATED
    # The dependency scanner also visits includes inside DREAMCAST guards.
    search = [source.parent, root, generated, Path('engine/dc')]
    return native.include_inputs(source, search, [root, generated])


def compile_unit(source, keys, fresh, *, objdir=Path('build/obj'), defines=(), sections=None):
    generated = objdir.parent / 'gen'
    tree = compilation_tree(source, sections)
    cw = tree == 'src'
    if tree in ('src', 'src_shc') and source.suffix == '.c':
        inputs = game_inputs(source, generated=generated)
    else:
        inputs = unit_inputs(source, tree)
    if source in native.ALIGNED_POOLS:
        inputs.add(native.SHCKIT)
    if source in rswap.SOURCES:
        inputs.add(Path(rswap.__file__))
    flags = b''.join(b'-D' + name.encode() for name in defines)
    digest = sha256(keys[tree] + flags + fingerprint(inputs)).hexdigest()
    folder = objdir / source
    output = folder / ('unit.o' if cw else 'unit.obj')
    stamp = folder / 'hash'
    rebuilt = fresh or not (stamp.exists() and output.exists() and
                            stamp.read_text() == digest + sha256(output.read_bytes()).hexdigest())
    if rebuilt:
        stamp.unlink(missing_ok=True)
        if cw:
            native.codewarrior(source, folder, defines=defines, generated=generated)
        else:
            native.compile_unit(source, folder, inputs=inputs, defines=defines, generated=generated)
    data = output.read_bytes()
    obj = (sh_elf.Object if cw else rof.Object)(data)
    if rebuilt:
        stamp.write_text(digest + sha256(data).hexdigest())
    return output, obj, rebuilt


def section_alignment(image, src, key, section):
    """Minimum alignment at the start of a linked block in the game image."""
    # Katana Include/linker.lcf raises the input alignment with ALIGNALL.
    # C and D are user sections. CSG and DSG are the corresponding SDK
    # sections. SHC-compiled game data tables reconstruct parts of the user
    # data block, including the individually named DSG sections.
    if image.file in ('1ST_READ.BIN', 'JET.BIN', 'JET_PAL.BIN') and not section.code:
        # The array handlers follow the packed exception record on a word boundary.
        if src == Path('src/system/cpp_array_unwind.c') and key == '.data':
            return max(4, section.align)
        if key in ('DSG32', 'CSG32', 'D32', 'C32'):
            return max(32, section.align)
        if key in ('C', 'D', 'CSG', 'DSG', '.data', '.rodata') or (
                src.parts[0] == 'src' and key.startswith('DSG')):
            return max(8, section.align)
    return section.align


def bss_bounds(image, src, key, symbols):
    # The game and SDK startup routines clear separate ranges. Both can
    # contain sections named BSG.
    if (image.zero_fill and src.parts[0] == 'sdk' and key.startswith('BSG')
            and '_sdk_bss_start' in symbols):
        return '_sdk_bss_start', '_sdk_bss32_end'
    return image.zero_fill


def bindings(image, objects):
    """Check the entire symbol graph before linking even one of its members."""
    symbols = image.symbols.copy()
    used, spans = set(image.zero_fill or ()), []
    for src, starts in image.units.items():
        obj = objects[src][1]
        expected = {k for k, s in obj.sections.items() if s.size}
        if not starts or starts.keys() != expected:
            raise ValueError(f'{src}: sections differ, expected {expected}, given {list(starts)}')
        for key, address in starts.items():
            s = obj.sections[key]
            # App data can be split across source files in the middle of
            # a contiguous block. The SDK inputs retain object boundaries.
            align = section_alignment(image, src, key, s) if src.parts[0] == 'sdk' else s.align
            if address % align:
                raise ValueError(f'{src}: {key} needs {align}-byte alignment')
            if not s.data and image.zero_fill:
                used.update(bss_bounds(image, src, key, image.symbols))
            spans.append((address, address + s.size, src, key))
        for name, (key, offset) in obj.exports.items():
            if offset > obj.sections[key].size:
                raise ValueError(f'{src}: {name} is outside {key}')
            unique(symbols, name, starts[key] + offset)
        used.update(obj.imports)
    spans.sort()
    for left, right in zip(spans, spans[1:]):
        if left[1] > right[0]:
            raise ValueError(f'{image.file}: sections overlap {left} and {right}')
    # SDK revisions sometimes import different names for the same entry.
    # Resolve only direct references to real object exports.
    exports = symbols.keys() - image.symbols.keys()
    for name, target in image.aliases.items():
        if target not in exports:
            raise ValueError(f'{image.file}: {name} requires object export {target}')
        unique(symbols, name, symbols[target])
    if used - symbols.keys():
        raise ValueError(f'{image.file}: unresolved {sorted(used - symbols.keys())}')
    unused = (image.symbols.keys() | image.aliases.keys()) - used
    if unused:
        raise ValueError(f'{image.file}: unused {sorted(unused)}')
    return symbols


def link_unit(image, src, compiled, symbols, crosscheck):
    file, obj, _ = compiled
    starts = image.units[src]
    imports = {name: symbols[name] for name in obj.imports}
    addresses = starts.copy()
    for name, value in imports.items():
        if addresses.setdefault(name, value) != value:
            raise ValueError(f'{src}: import conflicts with section {name}')
    linked = {}
    for key, addr in starts.items():
        sec = obj.sections[key]
        if sec.data:
            linked[key] = sec.linked(addresses, image.fill)
        elif sec.code or not key.lower().startswith(('b', '.bss')):
            raise ValueError(f'{src}: uninitialized section {key}')
        elif image.zero_fill:
            bounds = bss_bounds(image, src, key, symbols)
            lo, hi = (symbols[name] for name in bounds)
            if not lo <= addr < addr + sec.size <= hi:
                raise ValueError(f'{src}: {key} outside BSS at {addr:08x}')
    if crosscheck:
        linker = sh_elf.native_link if file.suffix == '.o' else native.link
        try:
            check = linker(file, starts, imports, disc.RELEASE.directory('build/native') / image.file / src)
        except ValueError as error:
            raise ValueError(f'{image.file}: {src}: {error}') from error
        # The Hitachi S-record converter omits reserved bytes in a section.
        # Only those holes may be absent. Never infer a missing emitted byte.
        for key, data in linked.items():
            base = starts[key]
            for start, end in obj.sections[key].reserved:
                for offset in range(start, end):
                    check.setdefault(base + offset, image.fill)
            try:
                check_data = bytes(check.pop(a) for a in range(base, base + len(data)))
            except KeyError as exc:
                raise ValueError(f'{src} {key}: native link missing byte at {exc.args[0]:08x}') from exc
            if check_data != data:
                raise ValueError(f'{src} {key}: native link disagrees')
        if check:
            raise ValueError(f'{src}: native writes outside declared sections')
    return linked


def code_kind(src):
    if src in rswap.SOURCES:
        return 'rswap'
    if src in native.ALIGNED_POOLS:
        return 'layout'
    if src.suffix in ('.src', '.s'):
        return 'assembly'
    # Count every unit containing inline assembly conservatively, including
    # CodeWarrior inline helpers defined by a local header.
    tree = compilation_tree(src)
    files = game_inputs(src) if tree in ('src', 'src_shc') else unit_inputs(src, tree)
    return 'mixed' if native.has_inline_assembly(files) else 'C'


# US v1.005 application intervals. Exclude the startup, runtime, network
# middleware, JPEG codec and FPU helpers. The chunk vertex routine sits
# between the Ninja and Sofdec blocks. These boundaries only classify gaps.
APPLICATION_RANGES = (
    (0x8c014070, 0x8c0ca988),
    (0x8c0cb0a4, 0x8c0d0638),
    (0x8c0d8080, 0x8c101580),
    (0x8c1032c0, 0x8c1044a0),
    (0x8c2956e0, 0x8c295810),
)


def overlap_size(lo, hi, ranges):
    return sum(max(0, min(hi, b) - max(lo, a)) for a, b in ranges)


def compose(image, objects, linked, original, symbols):
    output = bytearray(len(original))
    cursor = image.base
    counts = Counter()
    regions = []
    for lo, hi in image.ranges:
        if not cursor <= lo < hi <= image.base + len(output):
            raise ValueError(f'bad code range {lo:x}-{hi:x}')
        cursor = hi
    for src, blocks in linked.items():
        for key, data in blocks.items():
            lo = image.units[src][key]
            hi = lo + len(data)
            section = objects[src][1].sections[key]
            if section.code:
                if not any(a <= lo < hi <= b for a, b in image.ranges):
                    raise ValueError(f'{src}: code outside code regions at {lo:08x}')
                if key == 'NOP_PAD':
                    # Link and check explicit NOP tails. Account for these
                    # bytes as padding and exclude them from both code totals.
                    if (src.suffix != '.src' or section.relocs or
                            data != b'\x09\x00' * (len(data) // 2)):
                        raise ValueError(f'{src}: invalid SH-4 NOP padding')
                    counts['padding'] += len(data)
                    counts['code_padding'] += len(data)
                else:
                    counts[code_kind(src)] += len(data)
            elif any(a < hi and b > lo for a, b in image.ranges):
                raise ValueError(f'{src}: data in code region at {lo:08x}')
            else:
                counts['data'] += len(data)
            regions.append((lo, hi, src, key, data))
    # The game BIN includes the whole cleared B..B32 range at the end.
    # Use the BSS bounds read by startup. Count this range separately.
    if image.zero_fill:
        lo, hi = (symbols[n] for n in image.zero_fill)
        if not image.base <= lo < hi == image.base + len(output):
            raise ValueError(f'{image.file}: invalid terminal BSS')
        if any(a < hi and b > lo for a, b in image.ranges):
            raise ValueError(f'{image.file}: BSS overlaps code')
        counts['zero_fill'] = hi - lo
        regions.append((lo, hi, Path('zero-fill'), 'B..B32', bytes(hi-lo)))
    cursor = image.base
    report = []

    def copy_gap(lo, hi):
        report.append(f'{lo:08x} {hi:08x} disc')
        gap = slice(lo - image.base, hi - image.base)
        output[gap] = original[gap]
        if disc.RELEASE.region == 'us' and image.file == disc.BOOT:
            for start, end in image.ranges:
                counts['disc_application'] += overlap_size(max(lo, start), min(hi, end), APPLICATION_RANGES)

    for lo, hi, src, key, data in sorted(regions, key=lambda r: r[:2]):
        if not cursor <= lo < hi <= image.base + len(output):
            raise ValueError(f'bad output interval for {src} at {lo:08x}')
        start, end = lo - image.base, hi - image.base
        if cursor < lo:
            # Apply linker alignment only between distinct blocks. Never
            # infer alignment from gap contents or pad up to the BSS boundary.
            align = (section_alignment(image, src, key, objects[src][1].sections[key])
                     if src in objects else 1)
            if cursor > image.base and lo - cursor == -cursor % align:
                padding = bytes([image.fill]) * (lo - cursor)
                if original[cursor-image.base:start] != padding:
                    raise ValueError(f'{image.file}: incorrect alignment padding at {cursor:08x}')
                output[cursor-image.base:start] = padding
                counts['padding'] += lo - cursor
                counts['code_padding'] += overlap_size(cursor, lo, image.ranges)
                report.append(f'{cursor:08x} {lo:08x} align {align}')
            else:
                copy_gap(cursor, lo)
        if data != original[start:end]:
            i = next(i for i, b in enumerate(data) if b != original[start + i])
            raise ValueError(f'{image.file} {src} {key} at {lo+i:08x}: '
                             f'compiled {data[i]:02x}, disc {original[start+i]:02x}')
        output[start:end] = data
        report.append(f'{lo:08x} {hi:08x} {src} {key}')
        cursor = hi
    if cursor < image.base + len(output):
        copy_gap(cursor, image.base + len(output))
    disc.checked(image.file, output)
    return output, counts, report


def progress(image, objects, counts, total_bytes, extracted_data=0):
    by_group = Counter()
    for src in image.units:
        group = ('sdk' if src.parts[0] == 'sdk' else
                 'system' if src.parent == Path('src/system') else 'application')
        by_group[group] += sum(len(s.data) for name, s in objects[src][1].sections.items()
                               if s.code and name != 'NOP_PAD')
    languages = ('C', 'mixed', 'assembly', 'layout', 'rswap')
    code = sum(counts[k] for k in languages)
    if sum(by_group.values()) != code:
        raise ValueError(f'{image.file}: inconsistent code accounting')
    total = sum(b - a for a, b in image.ranges) - counts['code_padding']
    copied = total_bytes - code - counts['data'] - counts['zero_fill'] - counts['padding']
    stats = dict(units=len(image.units), file_bytes=total_bytes, code_bytes=total,
                matched_code=code, matched_data=counts['data'],
                disc_code=total-code,
                zero_fill=counts['zero_fill'], disc_bytes=copied,
                padding=counts['padding'], code_padding=counts['code_padding'],
                by_language={k: counts[k] for k in languages},
                by_group={k: by_group[k] for k in ('application', 'system', 'sdk')})

    # Report private initialized zeros separately from identified data.
    unknown = Path('src/unidentified_zeros.c')
    if unknown in image.units:
        obj = objects[unknown][1]
        section = obj.sections.get('.data')
        if (set(image.units[unknown]) != {'.data'} or not section or section.code
                or section.relocs or section.reserved or obj.imports or obj.exports
                or not section.data or any(section.data)):
            raise ValueError(f'{unknown}: expected only private, initialized zero data')
        stats['unidentified_zero_fill'] = len(section.data)
        stats['matched_data'] -= len(section.data)

    # Generated initializers are linked and checked with their containing
    # sections. Keep their payloads separate from hand-authored data.
    if extracted_data:
        if not 0 < extracted_data <= stats['matched_data']:
            raise ValueError(f'{image.file}: generated content exceeds linked data')
        stats['extracted_data'] = extracted_data
        stats['matched_data'] -= extracted_data

    if disc.RELEASE.region == 'us' and image.file == disc.BOOT:
        if counts['disc_application'] > stats['disc_code']:
            raise ValueError('application gaps exceed total unmatched code')
        stats['disc_application'] = counts['disc_application']
    return stats


def print_progress(name, stats):
    built = stats['matched_code']
    total = stats['code_bytes']
    if stats['disc_bytes']:
        state = 'partial' if stats['units'] else 'disc only'
    else:
        state = 'complete'
    lang = stats['by_language']
    group = stats['by_group']
    print(f"{name:14} {state:9} {stats['units']:4} units  "
          f"{built:9,}/{total:9,} code ({built/total if total else 0:.2%})  "
          f"disc code {stats['disc_code']:,}  linked data {stats['matched_data']:,}  "
          f"padding {stats['padding']:,}")
    if built:
        print(f"  application {group['application']:,}  system {group['system']:,}  "
              f"SDK/runtime {group['sdk']:,}    "
              f"C {lang['C']:,}  mixed {lang['mixed']:,}  assembly {lang['assembly']:,}  "
              f"layout {lang['layout']:,}  rswap {lang['rswap']:,}")

    if 'extracted_data' in stats:
        print(f"  Generated initializers {stats['extracted_data']:,} bytes from disc")

    if 'unidentified_zero_fill' in stats:
        print(f"  Unidentified zero data {stats['unidentified_zero_fill']:,} bytes")

    if 'disc_application' in stats:
        app = group['application']
        app_total = app + stats['disc_application']
        if app_total:
            print(f"  Game application only (estimated)  {app:,}/{app_total:,} code "
                  f"({app/app_total:.2%})  disc code {stats['disc_application']:,}")

def require_source(name, stats):
    if stats['disc_bytes']:
        raise ValueError(f"{name}: {stats['disc_bytes']:,} bytes still copied from disc "
                         f"including {stats['disc_code']:,} in the code ranges")


def compile_program(image, original, keys, fresh, pool):
    release = disc.RELEASE
    defines = program_defines(image.file)
    root = release.directory('build') / Path(image.file).stem if defines else Path('build')

    extracted = 0
    if 'JGR_SELECTOR' not in defines:
        extracted = content.generate(root/'gen', original, program=image.file)

    def compile_source(src):
        sections = image.units[src]
        macros = defines if src.parts[0] == 'src' or 'JGR_SELECTOR' in defines else ()
        return compile_unit(src, keys, fresh, objdir=root/'obj', defines=macros, sections=sections)

    return dict(zip(image.units, pool.map(compile_source, image.units))), extracted


def build(args):
    only = args.require_source or getattr(args, 'image', None)
    targets = list(images(only))
    originals = {image.file: disc.checked(image.file, (disc.ORIG/image.file).read_bytes())
                 for image in targets}
    keys = tool_keys()
    dest = disc.RELEASE.directory('build') / 'images'
    if only:
        # Keep the full-disc maps and the single-image maps independent.
        dest = disc.RELEASE.directory('build') / Path(only).stem / dest.name
    if dest.is_dir():
        shutil.rmtree(dest)
    stats = {}
    with ThreadPoolExecutor(args.jobs) as pool:
        for image in targets:
            if not image.units:
                raise ValueError(f'{image.file}: missing recovery map')
            objects, extracted = compile_program(image, originals[image.file], keys, args.fresh, pool)
            print(f'{len(objects)} sources, {sum(t[2] for t in objects.values())} recompiled')
            symbols = bindings(image, objects)
            results = pool.map(lambda s: link_unit(image, s, objects[s], symbols, args.native), image.units)
            linked = dict(zip(image.units, results))
            out, counts, report = compose(image, objects, linked, originals[image.file], symbols)
            dest.mkdir(exist_ok=True, parents=True)
            (dest/image.file).write_bytes(out)
            (dest/(image.file + '.map')).write_text('\n'.join(report)+'\n')
            (dest/(image.file + '.symbols')).write_text(''.join(
                f'{a:08x} {n}\n' for n, a in sorted(symbols.items(), key=lambda kv: kv[1])))
            stats[image.file] = progress(image, objects, counts, len(out), extracted)
            print_progress(image.file, stats[image.file])
    (dest/'progress.json').write_text(json.dumps(stats, indent=2) + '\n')
    if args.native:
        print('Native linkers agree on all assigned sections.')
    if args.complete:
        for name, result in stats.items():
            require_source(name, result)
    if args.require_source:
        require_source(args.require_source, stats[args.require_source])


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('-j', '--jobs', type=int, default=8)
    parser.add_argument('--native', action='store_true', help='also run Hitachi lnk and GNU SH ld')
    parser.add_argument('--fresh', action='store_true', help='ignore compiled objects')
    parser.add_argument('--complete', action='store_true', help='require every program to be complete')
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument('--image', choices=disc.DIGESTS, help='build only this executable')
    selection.add_argument('--require-source', choices=disc.DIGESTS,
                           help='build only this executable and reject any disc-backed gaps')
    try:
        build(parser.parse_args())
    except (ValueError, OSError) as exc:
        sys.exit(str(exc))
