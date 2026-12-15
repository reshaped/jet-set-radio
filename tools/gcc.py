"""Build the Dreamcast game with SuperH GCC, GNU as and SH4ZAM."""
import argparse
import fcntl
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

import build
import content
import disc
import inline

OUT = disc.RELEASE.port_dir
SH4ZAM = Path('external/sh4zam')
PROGRAM = disc.RELEASE.game
TARGET = ['-ml', '-m4-single-only', '-mfsca', '-mfsrra']
MATH = ['-ffast-math', '-ffp-contract=fast', '-mno-ieee']
SH4ZAM_FLAGS = ['-DSHZ_SH4_DOT_FIPR', '-DSHZ_ATAN2F_TERMS=7']
LAYOUT = ['-fno-strict-aliasing', '-fno-delete-null-pointer-checks', '-fwrapv', '-fpack-struct=4']
SECTIONS = ['-ffunction-sections', '-fdata-sections', '-fno-zero-initialized-in-bss']
LTO = ['-flto', '-ffat-lto-objects']
# Keep setjmp/longjmp fiber switching at -O0 without LTO. SDK units stay
# outside LTO because ninja uses SH-4 xmtrx/store-queue conventions and
# shinobi/sound contain non-volatile ISR and AICA-mailbox polling loops.
NO_OPT_SDK = {Path('sdk/shinobi/rfiber.c')}

# Replace game calls only. The engine still calls the ordinary Ninja entries
# when drawing the second pass, or forwarding a sprite after adjusting it.
CALLS = {
    'njSetCamera': 'port_camera',
    'njDrawSprite2D': 'port_sprite',
    'game_angle': 'port_angle',
    'game_sqrt': 'port_sqrt',
    'njSqrt': 'port_sqrt',
    'njInvertSqrt': 'port_inv_sqrt',
    'njDistanceP2P': 'port_point_distance',
    'game_acos': 'port_acos',
    'njSin': 'port_sin',
    'njCos': 'port_cos',
    'njTan': 'port_tan',
    'njScalor': 'port_length',
    'njScalor2': 'port_length_sqr',
    'njUnitVector': 'port_unit',
    'njOuterProduct': 'port_outer',
    'njInnerProduct': 'port_dot',
    'njAddVector': 'port_add',
    'njSubVector': 'port_sub',
    'vector_dot': 'port_dot',
    'vector_cross': 'port_cross',
    'vector_distance': 'port_distance',
    'horizontal_distance': 'port_horizontal',
    'step_cell_lighting': 'port_step_lights',
    'setup_view_cone': 'port_cone',
    'draw_patrol_car': 'port_draw_patrol_car',
    'draw_police_bike': 'port_draw_police_bike',
    'draw_sedan': 'port_draw_sedan',
}
ORIGINALS = {
    'src/stages/light_apply.c': 'step_cell_lighting',
    'src/motion/view.c': 'setup_view_cone',
    'src/task/math.c': 'horizontal_distance',
    'src/enemy/patrol_car/render.c': 'draw_patrol_car',
    'src/enemy/police_bike/render.c': 'draw_police_bike',
    'src/enemy/sedan/render.c': 'draw_sedan',
}
# The same Ninja primitives also draw projected trails. Apply the HUD
# transform only to game rectangles and sprite quads.
SCREEN = {
    'src/editor/brush_layers.c': ('njDrawPolygon2D', 'port_polygon'),
    'src/editor/editor_tools_draw.c': ('njDrawPolygon2D', 'port_polygon'),
    'src/draw/rectangle.c': ('njDrawPolygon2D', 'port_polygon'),
    'src/draw/sprite_quad.c': ('njDrawTexture', 'port_quad'),
}


def sources():
    image, = build.images(PROGRAM)
    # The MSL catch record belongs to CodeWarrior. The original diagnostic
    # register clear would overwrite values that the GCC ABI preserves.
    # engine/dc/math.c and xmtrx.c provide the SH4ZAM entry points.
    omit = {Path('src/system/cpp_catch.s'), Path('src/system/fpu.src'),
            Path('src/motion/matrix.src'), Path('src/motion/vector.src'),
            Path('src/motion/math.src'), Path('src/motion/direction.src'),
            Path('src/motion/interpolation.src'), Path('src/motion/radius.src'),
            Path('src/collision/distance.src')}
    game = [p for p in image.units if p not in omit]
    # CodeWarrior's __strcpy intrinsic leaves R0 undefined. GCC callers
    # of the standard function need the SDK implementation's return value.
    game.append(Path('sdk/runtime/strcpy.c'))
    engine = Path('engine/dc')
    return game + sorted(engine.glob('*.c')) + [engine/'divide.s', engine/'crash.s']


def switches(source, include):
    """Choose flags by owner. Keep inline-asm and setjmp units out of LTO."""
    if source.suffix in ('.src', '.s'):
        return [*TARGET, '-Wa,--little,--isa=sh4,--no-pad-sections,--fatal-warnings']
    tree = source.parts[0]
    flags = [*TARGET, *MATH, *SECTIONS, f'-frandom-seed={source}', '-std=gnu17', '-ffreestanding',
             '-DNDEBUG', '-DDREAMCAST', '-DNONMATCHING', *SH4ZAM_FLAGS,
             '-isystem', str(SH4ZAM/'include'), '-Wall', '-Wno-unknown-pragmas', '-Wno-unused',
             '-Werror', '-Wa,--isa=sh4,--fatal-warnings']
    # Keep external/sh4zam out of LTO so link-time LAYOUT (-fpack-struct=4)
    # cannot recompile out-of-line SH4ZAM routines with packed 8/16-byte types.
    if tree == 'external':
        return flags + ['-O2', '-Isdk/include']
    flags.extend(LAYOUT)
    flags.extend('-D' + name for name in build.program_defines(PROGRAM))
    if tree == 'sdk':
        sdk = Path('sdk')
        dirs = [sdk/'include', sdk, sdk/'shinobi', sdk/'sofdec']
        if source in NO_OPT_SDK:
            opt = '-O0'
        else:
            speed = source.parent.name == 'ninja' or source.name.startswith('adx_')
            opt = '-O2' if speed else '-Os'
        extra = ['-DKAMUI_111='] if source.parts[:2] == ('sdk', 'ninja') else []
        return flags + [opt, '-fno-toplevel-reorder', *extra,
                        *('-I'+str(d) for d in dirs if d.is_dir())]

    flags += ['-Isrc', '-I'+str(include), '-idirafter', 'sdk/include',
              '-funsigned-char']
    if tree == 'src' and source in build.shc_game_units():
        return flags + ['-Os', '-fno-toplevel-reorder']
    flags += LTO
    if tree == 'engine':
        return flags + ['-O3', '-DKAMUI_111=', '-Iengine/dc']
    hot = source.parts[1] in ('camera', 'collision', 'draw', 'effect', 'motion',
                              'player', 'task', 'stages')
    flags += ['-Iengine/dc', '-O2' if hot else '-Os']
    rename = CALLS.copy()
    rename.pop(ORIGINALS.get(str(source)), None)
    if str(source) in SCREEN:
        old, new = SCREEN[str(source)]
        rename[old] = new
    return flags + [f'-D{old}={new}' for old, new in rename.items()]


def dependencies(depfile):
    if not depfile.exists():
        return []
    text = depfile.read_text().replace('\\\n', ' ')
    # GNU Make escapes dollars by doubling them. Quotes in file names
    # are literal, while backslashes can escape spaces or a hash.
    names = text.partition(':')[2].replace('$$', '$')
    return [Path(re.sub(r'\\([ \t#\\])', r'\1', name))
            for name in re.findall(r'(?:\\.|[^\s\\])+', names)]


def checksum(path):
    return sha256(path.read_bytes()).hexdigest()


def fingerprint(source, command, depfile, *, started=None):
    digest = sha256(json.dumps(command).encode())
    for path in sorted({source, *dependencies(depfile)}):
        digest.update(os.fsencode(path) + b'\0')
        digest.update(bytes.fromhex(checksum(path)))
        # The splitter creates inline.s inside the unit's scratch folder.
        # All other inputs must predate the start of this compile.
        if (started is not None and path != depfile.parent/'inline.s'
                and path.stat().st_ctime_ns >= started):
            raise ValueError(f'{path} changed during compilation, run the build again')
    return digest.hexdigest()


def compile_unit(source, root, include, gcc, builtin, tools):
    folder = root/source
    folder.mkdir(parents=True, exist_ok=True)
    obj = folder/(source.stem+'.o')
    dep = folder/'unit.d'
    stamp = folder/'request'
    flags = switches(source, include)
    # The SDK can supply a whole assembly function through a header.
    # Run the splitter on its preprocessed C, including nested headers.
    split = source.suffix == '.src' or (source.parts[0] == 'sdk' and source.suffix == '.c')
    if source.suffix == '.c':
        flags += ['-nostdinc', '-idirafter', builtin]
    command = [tools['compiler'], tools['split'] if split else None, gcc, *flags]
    if obj.is_file() and stamp.is_file() and dep.is_file():
        try:
            if stamp.read_text() == fingerprint(source, command, dep) + checksum(obj):
                return obj, False
        except (FileNotFoundError, UnicodeDecodeError):
            pass
    stamp.unlink(missing_ok=True)
    dep.unlink(missing_ok=True)
    (folder/'inline.s').unlink(missing_ok=True)
    started = time.time_ns()
    actual = source
    if split:
        actual = inline.split(source, folder, Path('build/shckit'), gcc=gcc, flags=flags, depfile=dep)
    # Split C already has its depfile and comes back as a preprocessed .i.
    if actual.suffix == '.c':
        flags += ['-MD', '-MF', dep, '-MT', 'unit.o']
    elif actual.suffix == '.s':
        flags.append('-Wa,--MD,'+str(dep))
    result = subprocess.run([gcc, *flags, '-c', actual, '-o', obj],
                            env=inline.gcc_environment(), stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.stdout:
        sys.stderr.buffer.write(result.stdout)
    if result.returncode:
        raise ValueError(f'{source}: GCC failed')
    stamp.write_text(fingerprint(source, command, dep, started=started) + checksum(obj))
    return obj, True


def include_index(roots):
    # A new local header can shadow the one named in the old depfile.
    # File contents are hashed separately for each translation unit.
    paths = sorted(p for root in roots for p in root.rglob('*') if p.is_file())
    return sha256(b'\0'.join(map(os.fsencode, paths))).hexdigest()


def compiler_info(prefix):
    gcc = prefix+'gcc'

    def query(option):
        return subprocess.check_output([gcc, option], text=True).strip()

    version = query('-dumpfullversion')
    builtin = query('-print-file-name=include')
    specs = Path(query('-print-file-name=specs'))
    compiler = [version, checksum(specs) if specs.is_file() else None]
    for name in (gcc, query('-print-prog-name=cc1'), query('-print-prog-name=as')):
        compiler.append(checksum(Path(shutil.which(name) or name)))
    compiler.append(include_index([Path('src'), Path('sdk'), Path('engine/dc'),
                                   SH4ZAM/'include', SH4ZAM/'source/sh4', Path(builtin)]))
    tools = dict(compiler=compiler, split=[checksum(Path('tools/inline.py')), checksum(Path('build/shckit'))])
    return gcc, version, builtin, tools


def compile_all(prefix, jobs, stub):
    gcc, version, builtin, tools = compiler_info(prefix)
    if not (SH4ZAM/'include/sh4zam/shz_vector.h').is_file():
        raise ValueError('run git submodule update --init external/sh4zam')
    inputs = sources()
    library = sorted(p for p in (SH4ZAM/'source/sh4').glob('*') if p.suffix in ('.c', '.s'))
    if not library:
        raise ValueError('missing SH4ZAM sources')
    include = OUT/('include-stub' if stub else 'include')
    content.generate(include, None if stub else (disc.ORIG/PROGRAM).read_bytes())
    tools['compiler'].append(include_index([include]))
    root = OUT/('stub' if stub else 'obj')
    print(f'SuperH GCC {version}: {len(inputs)} game and SDK units, {len(library)} SH4ZAM units', flush=True)

    def compile_one(source):
        try:
            return compile_unit(source, root, include, gcc, builtin, tools)
        except (OSError, ValueError, subprocess.CalledProcessError) as error:
            print(source, error, file=sys.stderr)
            return None, False

    with ThreadPoolExecutor(jobs) as pool:
        work = list(pool.map(compile_one, inputs + library))
    failed = [p for p, (obj, _) in zip(inputs+library, work) if obj is None]
    if failed:
        raise ValueError(f'failed to compile {len(failed)} units: ' + ', '.join(map(str, failed[:16])))
    print(f'Recompiled {sum(changed for _, changed in work)} units.', flush=True)
    objects = [obj for obj, _ in work]
    archive = root/'libsh4zam.a'
    archive.unlink(missing_ok=True)
    archiver = prefix+'gcc-ar' if shutil.which(prefix+'gcc-ar') or Path(prefix+'gcc-ar').is_file() else prefix+'ar'
    subprocess.run([archiver, 'rcsD', archive, *objects[len(inputs):]], check=True)
    return objects[:len(inputs)], archive


def buffer_script(image):
    """Only the shared disc buffers have absolute addresses in the GCC game."""
    lines = []
    for name, address in image.symbols.items():
        if 0x8c800000 <= address < 0x8d000000:
            lines.append(f'PROVIDE({name} = {address:#x});')
    aliases = {**image.aliases, '_acosf': '_acos', '_powf': '_pow'}
    for name, target in aliases.items():
        lines.append(f'PROVIDE({name} = {target});')
    return '\n'.join(lines) + '\n'


def publish(folder, files):
    """Keep the previous executable, manifest and map together on an I/O error."""
    with tempfile.TemporaryDirectory(dir=folder) as backup:
        saved = Path(backup)
        changed = []
        try:
            for path in files:
                target = folder/path.name
                if target.exists():
                    os.link(target, saved/path.name)
                path.replace(target)
                changed.append(target)
        except BaseException:
            for target in reversed(changed):
                previous = saved/target.name
                if previous.exists():
                    previous.replace(target)
                else:
                    target.unlink()
            raise


def link(prefix, jobs, objects, archive, stub):
    image, = build.images(PROGRAM)
    folder = OUT/'stub' if stub else OUT
    buffers = folder/'buffers.ld'
    buffers.write_text(buffer_script(image))
    inputs = folder/'objects.rsp'
    inputs.write_text(''.join(shlex.quote(str(obj)) + '\n' for obj in objects))
    # LTO workers get an explicit budget. Make's jobserver descriptors do
    # not cross the subprocess boundary.
    env = os.environ.copy()
    env.pop('MAKEFLAGS', None)
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        tmp = Path(tmp)
        elf, raw = tmp/'game.elf', tmp/disc.BOOT
        command = [prefix+'gcc', *TARGET, *MATH, *LAYOUT, *SECTIONS, '-O2',
                   '-g0', '-Werror', '-Wa,--isa=sh4,--fatal-warnings',
                   f'-flto={jobs}', '-flto-partition=balanced', '-fuse-linker-plugin',
                   '-nostdlib', '-Wl,-T,config/dreamcast.ld,-T,'+str(buffers),
                   '-Wl,-Map,'+str(tmp/'game.map')+',--gc-sections',
                   '-Wl,--wrap=__sdivsi3_i4i,--wrap=__udivsi3_i4i',
                   '@'+str(inputs), archive, '-lgcc', '-o', elf]
        subprocess.run(command, check=True, env=env)
        subprocess.run([prefix+'objcopy', '-O', 'binary', elf, raw], check=True)
        size = raw.stat().st_size
        with raw.open('rb') as f:
            header = f.read(128)
        if header[48:64] != b'Lib Handle Start' or header[112:] != b'Lib Handle End  ':
            raise ValueError('invalid Shinobi header')
        if stub:
            print(f'Linked {len(objects)} units with placeholder assets ({size:,} bytes).')
            return
        report = dict(base=disc.DIGESTS[PROGRAM], sha256=checksum(raw), size=size,
                      gcc=subprocess.check_output([prefix+'gcc', '-dumpfullversion'], text=True).strip(),
                      units=len(objects))
        (tmp/'manifest.json').write_text(json.dumps(report, indent=2, sort_keys=True)+'\n')
        # The link map omits some local and LTO-generated callbacks.
        symbols = tmp/'game.sym'
        with symbols.open('wb') as output:
            subprocess.run([prefix+'nm', '-n', '--defined-only', elf], stdout=output, check=True)
        publish(folder, [elf, tmp/'game.map', symbols, raw, tmp/'manifest.json'])
        print(f'{folder/disc.BOOT}: {size:,} bytes')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-j', '--jobs', type=int, default=8)
    parser.add_argument('--check', action='store_true', help='link once with placeholder assets')
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    prefix = os.getenv('SH_PREFIX', 'tools/sh-elf/bin/sh-elf-')
    OUT.mkdir(parents=True, exist_ok=True)
    with (OUT/'.compile.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        objects, archive = compile_all(prefix, args.jobs, args.check)
        link(prefix, args.jobs, objects, archive, args.check)


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(str(exc))
