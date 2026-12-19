"""Build one object per source with Hitachi SHC, asmsh or CodeWarrior."""
from __future__ import annotations

import os
from pathlib import Path, PureWindowsPath
import re
import signal
import subprocess

import rswap

GENERATED = Path('build/gen')
WIBO = Path(os.environ.get('WIBO', '../wibo/build/installed/wibo')).absolute()
RELEASES = Path(os.environ.get('SHC_ROOT', '../toolchains/shc-releases'))
R11 = (RELEASES / 'R11').absolute()
R13 = (RELEASES / 'R13').absolute()
R32 = (RELEASES / 'R32').absolute()
TARGET = ['-cpu=sh4', '-endian=little']
SDK = '-section=p=PSG,c=CSG,d=DSG,b=BSG'
SHCKIT = Path('build/shckit')
ALIGNED_POOLS = {Path('sdk/ninja/njControl.c')}

ROUND_NEAREST = {
    '_i_ceils', '_i_flors', '_in_pows', 'adx_dcd', 'adx_fcch', 'adx_meter',
    'adx_tlk', 'consts', 'fm', 'gdfsif', 'kdapi', 'lcd_jgr', 'lsc', 'lsc_crs',
    'lsc_err', 'lsc_fs', 'lsc_ini', 'lsc_svr', 'njCalcPoints', 'njCheckBBox',
    'njCheckOverlappedRect', 'njCnkEasyBumpLight', 'njCnkModel',
    'njCnkMotSrc_jgr', 'njCnkSimpleBumpLight_jgr', 'njCollisionCheckBB',
    'njCollisionCheckBC', 'njCollisionCheckBS', 'njCollisionCheckCC',
    'njCollisionCheckSC', 'njCubicBezier', 'njDistancePL2PL', 'njGetBoxMinMax',
    'njGetCapsuleMinMax', 'njInitCamera', 'njLtSrcs3', 'njMirror',
    'njPointCamereInterest', 'njPopMatrixEx', 'njPushMatrixEx', 'njSetCamera',
    'njSystem', 'njTexFile', 'pdmain', 'pdvib', 'sg_sybt', 'sh4tmr', 'strncmp',
    'syChain', 'syMalloc', 'sy_g2_dma_close',
    'sy_g2_dma_end_interrupt_handler', 'sy_g2_dma_is_busy', 'sy_g2_dma_reset',
    'sy_g2_dma_resume', 'sy_g2_dma_set_prm', 'sy_g2_dma_set_protect',
    'sy_g2_dma_suspend', 'sy_g2_dma_trigger', 'sy_g2_fifo_is_empty',
    'sy_g2_sys_init', 'sy_g2_variable', 'sy_g2_version',
}


def compiler(source):
    # The PAL selector links the Ginsu disc loader built with SHC R32.
    if source == Path('sdk/shinobi/ginsu.c'):
        return R32
    # Use one release for the full Ninja chunk polygon and texture families.
    # R11 reproduces the near-plane branches and environment UV loads.
    if source.stem.startswith(('njCnkPolygon', 'njCnkTexture')):
        return R11
    if source.stem in (
        'njCnkSimplePolygonNearClip', 'njCnkSimplePolygonDbNearClip',
        'njCnkSimplePolygonD8EnvClip', 'njCnkSimplePolygonD8NearClip',
        'njCnkSimplePolygonEnv', 'njCnkSimplePolygonEnvClip',
        'njCnkSimplePolygonEnvDb', 'njCnkSimplePolygonEnvDbClip',
        'njCnkSimpleTextureBumpClip',
        'njCnkSimpleTextureD8Env', 'njCnkSimpleTextureD8EnvClip',
        'njCnkSimpleTextureD8NearClip', 'njCnkSimpleTextureEnv',
        'njCnkSimpleTextureEnvClip', 'njCnkSimpleTextureEnvDb',
        'njCnkSimpleTextureEnvDbClip', 'njCnkSimpleTextureD8EnvNearClip',
        'njCnkSimpleTextureDbNearClip', 'njCnkSimpleTextureEnvDbNearClip',
        'njCnkSimpleTextureEnvNearClip', 'njCnkSimpleTextureNearClip',
    ):
        return R11
    # R11 keeps the final squared component in FR3 for the cosine tests.
    distances = ('njDistanceP2L', 'njDistanceP2P', 'njDistanceL2L')
    if (source.stem.startswith('njIsParalell') or source.stem in distances
            or source.stem in ('njCollisionCheckBS', 'njCollisionCheckBC')):
        return R11
    return R13


def flags(source):
    if source.suffix == '.src':
        return []
    options = [*TARGET]
    if source.stem not in ('_duchek', '_unpack', '_xti', '_xtostr', '_log10'):
        options.append('-fpu=single')
    if (source.parts[:2] in (('sdk', 'sound'), ('sdk', 'middleware'))
            or source.parts[0] == 'src'
            or source.stem in ROUND_NEAREST
            or compiler(source) == R11):
        options.append('-round=nearest')
    if source.parts[:2] == ('sdk', 'runtime'):
        return options
    # SHC otherwise reuses the running total for the zero arguments
    # to memset and UngetChunk in ADXT_InsertSilence.
    if source.stem == 'adx_tlk3':
        options.append('-goptimize')
    if source.stem in ('njCollisionCheckSC', 'mpv_deli', 'mpv_err', 'mpv_frm'):
        return [*options, '-speed', '-macsave=0', SDK]
    if source == Path('sdk/shinobi/ginsu.c'):
        return [*options, '-speed', '-extra=a=800', '-macsave=0', SDK]
    # The tile setup keeps loop optimization enabled.
    if source.stem == 'tactrl_kamui_lib':
        return [*options, '-round=nearest', '-speed', '-extra=a=800', '-macsave=0', SDK]
    if source.stem.endswith('_kamui_lib'):
        return [*options, '-speed', '-noloop', '-extra=a=800', '-macsave=0', SDK]
    return [*options, '-size', '-macsave=0', SDK]


def run(tool, *args, commands=None, **env):
    with subprocess.Popen([WIBO, tool, *args], env={**os.environ, **env}, start_new_session=True,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT) as proc:
        try:
            out = proc.communicate(commands.encode() if commands else None, timeout=60)[0].decode(errors='replace')
        except BaseException:
            os.killpg(proc.pid, signal.SIGKILL)
            proc.wait()
            raise
    if proc.returncode or re.search(r'\([EWF]\)|TOTAL (ERRORS|WARNINGS) +[1-9]|\*\* (?:ERROR|WARNING)', out):
        raise ValueError(f'{tool.name} {args}: {out.strip()}')


def dos(path):
    return str(PureWindowsPath(path))


def check_pool_layout(original, aligned):
    """Allow only extra alignment and halfword reservation directives."""
    lines = iter(original.splitlines())
    expected = next(lines, None)
    for line in aligned.splitlines():
        if line == expected:
            expected = next(lines, None)
        elif line.split() not in ([b'.ALIGN', b'4'], [b'.RES.W', b'1']):
            raise ValueError(f'unexpected change in SHC assembly: {line!r}')
    if expected is not None:
        raise ValueError(f'missing SHC assembly line: {expected!r}')


def local_source(source):
    """Compiler overrides are keyed by paths relative to the checkout."""
    if source.is_absolute() or '..' in source.parts:
        path = source.resolve()
        if path.is_relative_to(Path.cwd()):
            return path.relative_to(Path.cwd())
    return source


def c_source(path, *, literals=True):
    """Splice C lines and replace comments with whitespace, optionally keeping literals."""
    text = re.sub(rb'\\\r?\n', b'', path.read_bytes())
    if literals and b'/' not in text:
        return text
    token = rb'("(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')|/\*.*?\*/|//[^\n]*'
    return re.sub(token, lambda m: m[1] if literals and m[1] else b' ', text, flags=re.S)


def has_inline_assembly(inputs):
    pattern = rb'^[ \t]*#[ \t]*pragma\s+(?:inline_)?asm\b|\basm\s*\{'
    return any(re.search(pattern, c_source(path, literals=False), re.M) for path in inputs)


def include_inputs(source, search, roots):
    """Track each reachable local file once, including cyclic and nested includes."""
    inputs = {source}
    pending = [source]
    fallback = False
    while pending:
        current = pending.pop()
        text = c_source(current)
        for spec in re.findall(rb'^[ \t]*#[ \t]*include\b(.*)', text, re.M):
            literal = re.match(rb'\s*([<"])([^">]+)[">]', spec)
            matches = set()
            if literal:
                name = literal[2].decode('ascii').replace('\\', '/')
                folders = [current.parent, *search] if literal[1] == b'"' else search
                # Include all candidates if a local filename shadows a root header.
                matches = {Path(os.path.normpath(folder / name)) for folder in folders
                           if (folder / name).is_file()}
            if not matches:
                if literal and literal[1] == b'<':
                    # Skip system headers outside the project.
                    continue
                # A macro include can select any local header. Follow its
                # literal includes too, even when they lead outside the roots.
                if not fallback:
                    matches = {p for root in roots for p in root.rglob('*') if p.is_file()}
                    fallback = True
            pending.extend(matches - inputs)
            inputs.update(matches)
    return inputs


def compile_unit(source, folder, *, root=None, inputs=None, defines=(), generated=GENERATED):
    """Use a dedicated scratch directory. Replaces unit.obj and any listings it emits."""
    source = local_source(source)
    folder.mkdir(parents=True, exist_ok=True)
    obj = folder / 'unit.obj'
    obj.unlink(missing_ok=True)
    asm = source
    if source.suffix == '.c':
        if root is None and source.parts[0] == 'src':
            includes = [source.parent, Path('src'), generated]
            roots = [Path('src'), generated]
        else:
            root = root or Path('sdk')
            includes = [root/'include', root, root/'shinobi', root/'sofdec']
            roots = [root]
        inc = ','.join(str(p) for p in includes if p.is_dir())
        if inputs is None:
            inputs = include_inputs(source, includes, roots)
        align = source in ALIGNED_POOLS
        inline = align or has_inline_assembly(inputs)
        if inline:
            asm = folder / ('shc.src' if align else 'unit.src')
            asm.unlink(missing_ok=True)
        shc = compiler(source)
        options = flags(source)
        if defines:
            options.append('-define=' + ','.join(defines))
        if source == Path('sdk/runtime/_in_logs.c') and 'JGR_SELECTOR' in defines:
            options.append('-round=nearest')
        run(shc/'shc.exe', source, f'-objectfile={asm if inline else obj}',
            '-code=asmcode' if inline else '-code=machinecode', *options,
            SHC_LIB=str(shc), SHC_TMP=str(folder), SHC_INC=inc)
        if not inline:
            return obj
        if align:
            # The Ninja pool starts on a word boundary with SHC's original
            # halfword reservation intact. Keep both listings for inspection.
            aligned = folder / 'unit.src'
            aligned.unlink(missing_ok=True)
            subprocess.run([SHCKIT, 'apply', '-p', 'align-pool', '-o', aligned, asm],
                           check=True)
            check_pool_layout(asm.read_bytes(), aligned.read_bytes())
            asm = aligned
    options = []
    if source == Path('sdk/msl/divide.src'):
        options.append('-define=SIGNED_ONLY=' + str(int('JGR_SELECTOR' in defines)))
    if source == Path('src/motion/chunk_vertices.src'):
        options.append('-define=SHINE_SCENERY=0')
    run(R32/'asmsh.exe', dos(asm), '-object='+dos(obj), *TARGET, '-sjis', '-private', *options)
    return obj


def motorola(path):
    """Read checked S-records without filling holes between sections."""
    result = {}
    seen_end = counted = False
    records = 0
    widths = {'0': 2, '1': 2, '2': 3, '3': 4, '5': 2, '6': 3, '7': 4, '8': 3, '9': 2}
    for line in path.read_text().splitlines():
        if seen_end or len(line) < 4 or line[0] != 'S' or line[1] not in widths:
            raise ValueError(f'{path}: malformed S-record stream')
        kind = line[1]
        width = widths[kind]
        raw = bytes.fromhex(line[2:])
        if len(raw) < width + 2 or raw[0] != len(raw) - 1 or sum(raw) & 255 != 255:
            raise ValueError(f'{path}: invalid record length or checksum')
        field = int.from_bytes(raw[1:1 + width], 'big')
        payload = raw[1 + width:-1]
        if kind in '56789' and payload:
            raise ValueError(f'{path}: unexpected S{kind} payload')
        if kind in '789':
            seen_end = True
        elif kind in '56':
            if counted or field != records:
                raise ValueError(f'{path}: invalid record count')
            counted = True
        elif kind in '123':
            if counted or field + len(payload) > 1 << (8 * width):
                raise ValueError(f'{path}: invalid data record')
            records += 1
            for i, value in enumerate(payload, field):
                if i in result:
                    raise ValueError(f'{path}: duplicate address {i:#x}')
                result[i] = value
    if not seen_end:
        raise ValueError(f'{path}: missing end record')
    return result


def link(obj, starts, imports, folder):
    """Return the bytes in the native S-records keyed by absolute address."""
    folder.mkdir(parents=True, exist_ok=True)
    absolute = folder / 'link.abs'
    records = folder / 'link.mot'
    for output in (absolute, records):
        output.unlink(missing_ok=True)
    commands = [f'input {dos(obj)}', f'output {dos(absolute)}', 'form a']
    for key, value in sorted(starts.items(), key=lambda kv: kv[1]):
        commands.append(f'start {key}({value:08x})')
    for name, address in imports.items():
        commands.append(f'define {name}({address:08x})')
    run(R32/'lnk.exe', '-noecho', commands='\n'.join([*commands, 'exit', '']))
    run(R32/'cnvs.exe', dos(absolute), dos(records))
    return motorola(records)


CW = Path('build/cw')
KATANA = Path(os.getenv('KATANA_ROOT', '../sdks/katana-sdks'))
MWASM = KATANA/'Katana-R11b/UtlDevCodeWarrior/Tools/Command_Line_Tools/mwasmshx.exe'
MWSHC = MWASM.with_name('mwshc.exe')
PLUGIN = KATANA/'Katana-R9/CodeWarrior/Bin/Plugins/Compiler/MW_C-C++_SH.dll'


def codewarrior(source, folder, *, adjust=True, defines=(), generated=GENERATED):
    """Compile a game unit. Pass adjust=False for stock compiler comparisons."""
    source = local_source(source)
    folder.mkdir(exist_ok=True, parents=True)
    out = folder/'unit.o'
    out.unlink(missing_ok=True)
    if source.suffix == '.s':
        run(MWASM, '-little', '-c', '-o', out, source)
        return out
    macros = ['-D' + name for name in defines]
    # R11b puts the last argument in the call delay slot for the sound
    # and collision handlers. The bank lookup needs its constant pool
    # between cases 15 and 16. The wave spawner reloads the area slot
    # after pushing the four stack arguments of the second create_task.
    # The enemy 18 flight state computes the address of the previous
    # position in the delay slot of register_segment.
    # The prop updates form the position address before play_effect
    # and set the sound type in its delay slot. Preparation callbacks
    # load the task ID in the register_sphere delay slot or set FR4
    # in the register_collision_track delay slot.
    # Full-width glyphs pass the last UV pointer on the stack and
    # compute the second pointer in the call delay slot. The reactive
    # prop pushes a null point list before forming the hit-list address.
    # The reflection probe forms the end pointer in the call delay
    # slot, accounting for the mask and task ID pushed on the stack.
    if source in rswap.SOURCES or source in (
        Path('src/text/make_kana.c'),
        Path('src/text/make_kanji.c'),
        Path('src/player/player_sound_init.c'),
        Path('src/stages/animated_prop_update.c'),
        Path('src/stages/bounce_prop_prepare.c'),
        Path('src/stages/light_prop_prepare.c'),
        Path('src/stages/one_way_group_prop_update.c'),
        Path('src/stages/one_way_prop_update.c'),
        Path('src/stages/prepare_reactive_prop.c'),
        Path('src/stages/spawn_prepare.c'),
        Path('src/stages/shibuya/gate_update.c'),
        Path('src/stages/shibuya/motion_update.c'),
        Path('src/stages/shibuya/swing_update.c'),
        Path('src/stages/shibuya/track_update.c'),
        Path('src/stages/shibuya/turn_update.c'),
        Path('src/stages/kogane/bounce_prepare.c'),
        Path('src/stages/kogane/impact_update.c'),
        Path('src/stages/kogane/mirror_update.c'),
        Path('src/stages/kogane/once_update.c'),
        Path('src/stages/kogane/track_prop_prepare.c'),
        Path('src/stages/swing_prop_update.c'),
        Path('src/stages/tilt_prop_prepare.c'),
        Path('src/stages/two_way_prop_update.c'),
        Path('src/stages/benten/update_loop_prop.c'),
        Path('src/stages/benten/update_body_loop.c'),
        Path('src/enemy/tank/effect_register.c'),
        Path('src/enemy/tank/flight.c'),
        Path('src/enemy/helicopter/effect_register.c'),
        Path('src/enemy/squad/pack_member_airborne.c'),
        Path('src/enemy/fire_squad/trail_motion.c'),
        Path('src/enemy/enemy_sound.c'),
        Path('src/event/hold_script_partner.c'),
        Path('src/event/hold_script_partner_clip.c'),
        Path('src/sound/effects/lookup_effect.c'),
        Path('src/event/loop_script_partner.c'),
        Path('src/event/loop_script_partner_clip.c'),
        Path('src/draw/probe_reflection.c'),
        Path('src/event/script_actor_sound.c'),
        Path('src/event/script_enemy_sound.c'),
        Path('src/event/script_model_sound.c'),
        Path('src/event/script_partner_sound.c'),
        Path('src/event/script_player_sound.c'),
        Path('src/enemy/start_enemy_wave.c'),
    ):
        # The JPEG decoder needs debug symbols for its register allocation.
        symbols = ['-sym', 'on'] if source == Path('src/system/jpeg_decode.c') else []
        run(MWSHC, '-lang', 'c', '-Cpp_exceptions', 'off', '-O4', *symbols, *macros,
            '-Isrc', f'-I{generated}', '-proc', 'SH4', '-endian', 'little',
            '-mw_fp', 'hard', '-o', out, source)
        if adjust and source in rswap.SOURCES and not rswap.apply(out):
            raise ValueError(f'{source}: no register swaps found')
        return out
    # R9 emits different register assignments with symbols enabled even
    # when the source sets optimization_level 0.
    debug = source in (Path('src/system/jpeg_downsample.c'), Path('src/system/jpeg_upsample.c'),
                       Path('src/system/jpeg_huffman.c'), Path('src/system/jpeg_encode.c'))
    options = ['-O4', '-g'] if debug else ['-O4']
    run(CW/'mwccwrap.exe', '-dll', PLUGIN, '-lang', 'c', '-Cpp_exceptions', 'off',
        *options, *macros, '-o', out, source, MWCIncludes=f'{source.parent};src;{generated}')
    return out
