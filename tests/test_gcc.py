"""Exercise the disc-free GCC build rules without requiring a cross compiler."""
from contextlib import contextmanager
from hashlib import sha256
import json
import os
from pathlib import Path
from unittest.mock import patch
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path('tools').absolute()))
import build
import dc
import disc
import gcc
import regions
import rswap


PORTS = {
    ('us', '60'): set(),
    ('jp', '60'): {'-DJGR_JP'},
    ('eu', '60'): {'-DJGR_EU'},
    ('eu', '50'): {'-DJGR_EU', '-DJGR_PAL50'},
}


@contextmanager
def port(region, pal):
    release = regions.RELEASES[region]
    digests = disc.checksums(release.sums, release)
    with (patch.object(regions, 'PAL', pal), patch.multiple(disc, RELEASE=release, DIGESTS=digests),
          patch.object(gcc, 'PROGRAM', release.game), patch.object(build, '_SHC_GAME_UNITS', None)):
        yield


class DreamcastBuildTest(unittest.TestCase):
    def test_port_source_inventory(self):
        # The selector runs only on the retail EU disc. GCC also omits the
        # MSL catch record, the FR12 through FR15 clear and the replaced math routines.
        shared = {p for p in Path('src').rglob('*') if p.suffix in ('.c', '.s', '.src')
                  and p.parent != Path('src/selector')}
        shared.remove(Path('src/system/cpp_catch.s'))
        shared.remove(Path('src/system/fpu.src'))
        shared.remove(Path('src/collision/distance.src'))
        for name in ('matrix', 'vector', 'direction', 'math', 'interpolation', 'radius'):
            shared.remove(Path(f'src/motion/{name}.src'))
        shared.update(p for p in Path('engine/dc').glob('*') if p.suffix in ('.c', '.s'))
        shared.add(Path('sdk/runtime/strcpy.c'))
        shared.update(gcc.SHINE_SOURCES)
        for region, pal in PORTS:
            with self.subTest(region=region, pal=pal), port(region, pal):
                game, = build.images(gcc.PROGRAM)
                expected = shared.union(
                    p for p in game.units
                    if p.parts[0] == 'sdk' and p.parts[:2] != ('sdk', 'ninja'))
                if region == 'us':
                    expected.remove(Path('src/save/labels.c'))
                    expected.remove(Path('src/save/settings_texture.c'))
                if region == 'jp':
                    expected.remove(Path('src/stages/grind_square/scroll.c'))
                units = gcc.sources()
                self.assertCountEqual(units, expected)
                self.assertFalse(any(p.parts[:2] == ('sdk', 'ninja') for p in units))
                self.assertTrue(rswap.SOURCES <= set(units))
                self.assertIn(Path('engine/dc/ninja_pvr.c'), units)
                self.assertIn(Path('engine/dc/ninja_tex.c'), units)
                self.assertIn(Path('engine/dc/ninja_xform.c'), units)
                self.assertIn(Path('engine/dc/ninja_cnk.c'), units)
                self.assertIn(Path('engine/dc/ninja_mod2d.c'), units)
                self.assertIn(Path('engine/dc/xmtrx.c'), units)
                self.assertIn(Path('engine/dc/math.c'), units)
                self.assertIn(Path('engine/dc/crash.s'), units)

    def test_scenery_outputs_are_separate_for_each_release(self):
        for region, pal in PORTS:
            with self.subTest(region=region, pal=pal), port(region, pal):
                release = disc.RELEASE
                self.assertEqual(dc.port_dir(release, '1'), release.port_dir)
                self.assertEqual(dc.port_dir(release, '0'), release.port_dir/'baseline')
        for invalid in ('', '2', 'yes', '0 1'):
            with self.assertRaisesRegex(SystemExit, 'SHINE_SCENERY'):
                dc.port_dir(disc.RELEASE, invalid)

    def test_scenery_switch_reaches_every_compiler_path(self):
        port_sources = [Path('engine/dc/ninja_pvr.c'), Path('engine/dc/ninja_cnk.c'), *gcc.SHINE_SOURCES]
        sources = [Path('src/main.c'), Path('src/stages/shibuya/maps.c'), Path('engine/dc/crash.s'),
                   Path('external/sh4zam/source/sh4/shz_matrix_sh4.c')]
        for source in port_sources + sources:
            with self.subTest(source=source):
                commands = []
                for mode in ('0', '1'):
                    with patch.object(gcc, 'SHINE_SCENERY', mode):
                        flags = gcc.switches(source, Path('include'))
                    self.assertEqual([f for f in flags if f.startswith('-DSHINE_SCENERY')],
                                     [f'-DSHINE_SCENERY={mode}'])
                    if source in port_sources:
                        for directory in ('engine/dc', 'sdk', gcc.SHINE/'include'):
                            self.assertIn(f'-I{directory}', flags)
                    flags.remove(f'-DSHINE_SCENERY={mode}')
                    commands.append(flags)
                self.assertEqual(*commands)

    def test_generate_includes_writes_content_and_partitions(self):
        for mode in ('0', '1'):
            for image in (None, b'game'):
                with (self.subTest(mode=mode, image=image), patch.object(gcc, 'SHINE_SCENERY', mode),
                      patch.object(gcc.content, 'generate') as content,
                      patch.object(gcc.assets, 'write_partitions') as partitions):
                    gcc.generate_includes(Path('include'), image)
                    content.assert_called_once_with(Path('include'), image)
                    partitions.assert_called_once_with(
                        Path('include'), gcc.assets.OUTPUT if image and os.environ.get('GDI') else None)

    def test_world_stub_never_reuses_previous_output(self):
        with (tempfile.TemporaryDirectory() as folder,
              patch.dict(os.environ, {'GDI': ''}),
              patch.object(gcc, 'SHINE_SCENERY', '1'),
              patch.object(gcc.assets, 'OUTPUT', Path(folder)/'assets'),
              patch.object(gcc, 'OUT', Path(folder))):
            root = Path(folder)
            archive = root/'assets/JETRADIO/STAGECHK.AFS'
            directory = root/'shine_worlds_meta.inc'
            (root/'STAGECHK.AFS').write_bytes(b'old world')
            directory.write_text('old directory')
            with patch('builtins.print'):
                self.assertIsNone(gcc.generate_worlds(root, False))
            self.assertIn('shine_districts[7] = {{0}}', directory.read_text())
            archive.parent.mkdir(parents=True)
            archive.write_bytes(b'invalid original')
            with self.assertRaisesRegex(ValueError, 'STAGECHK.AFS differs'):
                gcc.generate_worlds(root, False)
            self.assertIsNone(gcc.generate_worlds(root, True))

    def test_disc_rejects_the_other_scenery_build(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(dc, 'OUT', Path(tmp)):
            program = b'other build'
            report = dict(base=disc.DIGESTS[dc.RELEASE.game], sha256=sha256(program).hexdigest(),
                          shine_scenery=1 - int(dc.SHINE_SCENERY))
            (dc.OUT/dc.PROGRAM).write_bytes(program)
            (dc.OUT/'manifest.json').write_text(json.dumps(report))
            with self.assertRaisesRegex(ValueError, 'manifest'):
                dc.rebuild(dc.OUT/'absent.gdi')

    def test_regional_compile_flags(self):
        for (region, pal), defines in PORTS.items():
            with self.subTest(region=region, pal=pal), port(region, pal):
                data = gcc.switches(Path('src/stages/shibuya/maps.c'), Path('build/stub'))
                self.assertNotIn('-flto', data)
                self.assertIn('-fno-toplevel-reorder', data)
                for name in ('src/main.c', 'engine/dc/pace.c', 'sdk/shinobi/syChain.c'):
                    flags = gcc.switches(Path(name), Path('build/stub'))
                    self.assertEqual({f for f in flags if f.startswith('-DJGR_')}, defines)

    def test_only_the_shared_asset_buffers_have_fixed_addresses(self):
        for region, pal in PORTS:
            with self.subTest(region=region, pal=pal), port(region, pal):
                image, = build.images(gcc.PROGRAM)
                script = gcc.buffer_script(image)
                for name, address in image.symbols.items():
                    assignment = f'PROVIDE({name} = {address:#x});'
                    self.assertEqual(assignment in script, 0x8c800000 <= address < 0x8d000000)
                for name, target in image.aliases.items():
                    self.assertIn(f'PROVIDE({name} = {target});', script)

    def test_hud_transform_excludes_projected_trails(self):
        def flags(name):
            return gcc.switches(Path(name), Path('build/stub'))
        self.assertIn('-DnjDrawTexture=port_quad', flags('src/draw/sprite_quad.c'))
        self.assertNotIn('-DnjDrawTexture=port_quad', flags('src/task/trail_strip.c'))
        self.assertIn('-DnjDrawPolygon2D=port_polygon', flags('src/editor/brush_layers.c'))
        self.assertNotIn('-DnjDrawPolygon2D=port_polygon', flags('src/task/sliding_panel.c'))
        self.assertNotIn('-DnjSetCamera=port_camera', flags('engine/dc/wide.c'))
        self.assertNotIn('-DnjSetCamera=port_camera', flags('engine/dc/ninja_xform.c'))

    def test_only_the_shine_tick_schedules_hits(self):
        option = '-Dcheck_collisions=port_check_collisions'
        for mode in ('0', '1'):
            with patch.object(gcc, 'SHINE_SCENERY', mode):
                for unit in ('src/task/tick.c', 'src/collision/dispatch.c', 'engine/dc/pace.c'):
                    flags = gcc.switches(Path(unit), Path('build/stub'))
                    self.assertEqual(option in flags, mode == '1' and unit == 'src/task/tick.c')

    def test_optimization_and_lto_policy(self):
        def flags(name):
            return gcc.switches(Path(name), Path('build/stub'))
        rfiber = flags('sdk/shinobi/rfiber.c')
        self.assertIn('-O0', rfiber)
        self.assertNotIn('-flto', rfiber)
        self.assertIn(Path('sdk/shinobi/rfiber.c'), gcc.NO_OPT_SDK)
        self.assertNotIn('-DSHINE_OCRAM=1', flags('engine/dc/wide.c'))
        self.assertNotIn('-DSHINE_OCRAM=1', flags('engine/dc/ninja_cnk.c'))
        self.assertNotIn('-fpack-struct=4', flags('engine/dc/ninja_cnk.c'))
        self.assertNotIn('-fpack-struct=4', flags(gcc.SHINE/'src/pvr/hw_dc.c'))
        self.assertIn('-fpack-struct=4', flags('src/main.c'))
        shz = flags('external/sh4zam/source/sh4/shz_matrix_sh4.c')
        self.assertNotIn('-flto', shz)
        self.assertNotIn('-fpack-struct=4', shz)
        self.assertIn('-frandom-seed=external/sh4zam/source/sh4/shz_matrix_sh4.c', shz)
        hud = flags('src/hud/draw_health_meter.c')
        self.assertIn('-Iengine/dc', hud)
        self.assertIn('-flto', hud)
        self.assertIn('-frandom-seed=src/hud/draw_health_meter.c', hud)
        xmtrx = flags('engine/dc/xmtrx.c')
        self.assertIn('-flto', xmtrx)
        for unit in (hud, xmtrx, shz, flags('engine/dc/ninja_xform.c')):
            self.assertIn('-ffast-math', unit)
            self.assertIn('-ffp-contract=fast', unit)
            self.assertIn('-mno-ieee', unit)
            self.assertIn('-DSHZ_SH4_DOT_FIPR', unit)
            self.assertIn('-DSHZ_ATAN2F_TERMS=7', unit)
        data = flags('src/stages/shibuya/maps.c')
        self.assertNotIn('-flto', data)
        self.assertIn('-fno-toplevel-reorder', data)

    def test_generated_include_and_shadowing(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            src = root/'probe.c'
            src.write_text('#include "local.h"\n')
            include = root/'include'
            include.mkdir()
            header = include/'local.h'
            header.write_text('#define COUNT 2\n')
            dep = root/'unit.d'
            names = ' '.join(str(path).replace(' ', '\\ ') for path in (src, header))
            dep.write_text(f'unit.o: {names}\n')
            before = gcc.fingerprint(src, [], dep)
            names = gcc.include_index([root])
            header.write_text('#define COUNT 3\n')
            self.assertNotEqual(before, gcc.fingerprint(src, [], dep))
            self.assertEqual(names, gcc.include_index([root]))
            (root/'local.h').write_text('#define COUNT 4\n')
            self.assertNotEqual(names, gcc.include_index([root]))

    def test_reject_stamp_for_headers_changed_during_compile(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            work = root/'build'
            work.mkdir()
            source, header, depfile = root/'unit.c', root/'unit.h', work/'unit.d'
            source.touch()
            header.touch()
            depfile.write_text('unit.o: ' + str(header).replace(' ', '\\ ') + '\n')
            with self.assertRaisesRegex(ValueError, 'changed during compilation'):
                gcc.fingerprint(source, [], depfile, started=header.stat().st_ctime_ns)

    def test_local_include_variables_stay_out_of_cross_builds(self):
        with patch.dict(os.environ, CPATH='host', C_INCLUDE_PATH='other'):
            env = gcc.inline.gcc_environment()
            self.assertNotIn('CPATH', env)
            self.assertNotIn('C_INCLUDE_PATH', env)
            self.assertEqual(os.environ['CPATH'], 'host')

    def test_depfile_escaping(self):
        with tempfile.TemporaryDirectory() as tmp:
            dep = Path(tmp)/'unit.d'
            dep.write_text('unit.o: name\\ with\\ spaces.h cost$$1.h \\\n f\\#1.h owner\'s.h\n')
            self.assertEqual(gcc.dependencies(dep),
                             list(map(Path, ['name with spaces.h', 'cost$1.h', 'f#1.h', "owner's.h"])))

    def test_last_publication_failure_preserves_previous_build(self):
        with tempfile.TemporaryDirectory() as tmp:
            dest = Path(tmp)
            stage = dest/'new'
            stage.mkdir()
            (dest/disc.BOOT).write_bytes(b'previous')
            (stage/disc.BOOT).write_bytes(b'rebuilt')
            (stage/'game.elf').write_bytes(b'new file')
            with self.assertRaises(FileNotFoundError):
                gcc.publish(dest, [stage/'game.elf', stage/disc.BOOT, stage/'manifest.json'])
            self.assertEqual((dest/disc.BOOT).read_bytes(), b'previous')
            self.assertFalse((dest/'game.elf').exists())
