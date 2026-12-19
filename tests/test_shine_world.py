"""Build and exercise the same bank directory as the Dreamcast executable."""
import json
import os
from pathlib import Path
import shlex
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import assets
import content
import disc
import gcc

SHINE = Path(os.environ.get('SHINE', 'external/shine'))
if (SHINE / 'tools/shnw.py').is_file():
    import shine_world as world
else:
    raise unittest.SkipTest('set SHINE to a checkout with the SHNW compiler')

IMAGE = disc.ORIG / disc.RELEASE.game
FILES = assets.OUTPUT / 'JETRADIO'


class StripTests(unittest.TestCase):
    def test_placement_ranges(self):
        for group in range(4):
            for offset in (0, 4, 0x123450, 0x2dfff0):
                for near, far in ((1, 1), (0, 4), (1, 0), (31, 26), (26, 31)):
                    tag = world._mesh_range(offset, group, (near, far))
                    self.assertEqual(tag & 3, group)
                    self.assertEqual(tag & 0x3ffffc, offset)
                    self.assertEqual(tag >> 27, near)
                    self.assertEqual(tag >> 22 & 31, far)
        for args in ((-4, 0, (1, 0)), (5, 2, (1, 1)), (0x2dfff4, 0, (1, 1)),
                     (0, 4, (1, 0)), (4, 1, (0, 0)), (4, 0, (32, 1)), (4, 1, (1, 32))):
            with self.assertRaises(ValueError):
                world._mesh_range(*args)

    def test_material_state_and_draw_order(self):
        def words(*values):
            return struct.pack(f'<{len(values)}H', *values)

        def strip(i):
            return words(0x0840, 6, 1, 3, i, i+1, i+2, 0)

        def parse(chunk):
            runs = []
            vertices = {i: ((i, 0, 0), None, (1, 1, 1, 1)) for i in range(9)}
            world._parse_plist(chunk + words(255), world.BASE, vertices, 0, 0, False, runs)
            return runs

        runs = parse(words(0x0911, 2, 0x8080, 0x8080) + strip(0))
        self.assertEqual(runs[0][0][5] & world.TSP_FACTORS, 0x24000000)
        self.assertEqual(runs[0][1][0][0][0][5:], (1, 1, 1, 1))
        runs = parse(words(0x0901) + strip(0) + words(0x2501) + strip(3) +
                     words(0x0901) + strip(6))
        self.assertEqual([s[0][0] for _, strips in runs for s, _ in strips], [0, 3, 6])
        for bad in (words(0x0911, 0), words(0x0843, 3), strip(0),
                    words(0x0901) + strip(8), words(0x0901) + strip(0)[:-4]):
            with self.assertRaises(ValueError):
                parse(bad)

    def test_uv_precision_and_color(self):
        self.assertTrue(world.uv16_close(0.25, -1))
        self.assertFalse(world.uv16_close(1025 / 1024, 0))
        self.assertFalse(world.uv16_close(0, -257 / 256))
        self.assertFalse(world.rgb565_exact(0x7fffffff))
        self.assertFalse(world.rgb565_exact(0xff112233))
        self.assertTrue(world.rgb565_exact(0xffffffff))
        self.assertTrue(world._seg_hits_tri_3d((0, 0, 0), (10, 0, 0), (1, -1, 0),
                                                (1, 1, 0), (2, 0, 0)))

    def test_submission(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'shine_worlds_meta.inc').write_text(
                '#define SHINE_MAX_BLOCKS 2\n#define SHINE_MAX_HEADERS 2\n'
                '#define SHINE_MAX_BANKS 2\n')
            exe = root / 'submit'
            subprocess.run([
                *shlex.split(os.environ.get('CC', 'cc')), '-std=gnu17', '-O2', '-ffast-math',
                '-fno-strict-aliasing', '-Wall', '-Wextra', '-Werror', '-Wno-unknown-pragmas',
                '-DDREAMCAST', '-DSHINE_SCENERY=1', '-DNONMATCHING', '-DKAMUI_111',
                '-Iengine/dc', '-Isdk', '-I', root, '-I', SHINE / 'include',
                '-isystem', 'external/sh4zam/include', '-idirafter', 'sdk/include',
                'tests/shine_submit.c', SHINE / 'src/core/world.c', SHINE / 'src/pvr/world.c',
                'external/sh4zam/source/sw/shz_xmtrx_sw.c', '-lm', '-o', exe], check=True)
            subprocess.run([exe], check=True)

    def test_shadow_boundary(self):
        strip = [(i, i % 2, 0, 0, 0, 1, 1, 1, 1) for i in range(7)]
        def shade(tri, volumes, stats):
            return [(tri, min(v[0] for v in tri) >= 3)]
        with patch.object(world, 'apply_shadows_to_triangle', shade):
            runs = list(world.lit_strips([(strip, True)], [1], {}))
        self.assertEqual([(len(s), rev) for s, rev in runs], [(5, True), (4, False)])
        self.assertNotEqual(runs[0][0][-1][5], runs[1][0][1][5])

    def test_projection_limit(self):
        strip = [(i, i % 2, 0, 0, 0, 1, 1, 1, 1) for i in range(world.MAX_POS + 4)]
        runs = world.lit_strips([(strip, False)], [], {})
        blocks = list(world.pack_blocks(runs, (0, False, 0, 0, 0, 0, True, False)))
        self.assertEqual([len(b['corners']) for b in blocks], [world.MAX_POS, 6])
        self.assertEqual(blocks[0]['positions'][-2:], blocks[1]['positions'][:2])
        for b in blocks:
            self.assertEqual(sum(bool(c[1] & world.CORNER_EOL) for c in b['corners']), 1)

    def test_ground_search_hint(self):
        def corner(x, y, z):
            return (x, y, z, 0, 0, 0xffffffff)

        def skips(strips, lid=world.WLIST_OPAQUE):
            material = lid, False, 0, 0, 0, 0, True, False
            block, = world.pack_blocks([(s, False) for s in strips], material)
            return bool(block['corner_mode'] & world.shnw.BLOCK_NO_GROUND)

        wall = [corner(0, 0, 0), corner(160, 0, 0), corner(160, 90, 0)]
        road = [corner(0, 0, 0), corner(32, 0, 0), corner(32, 0, 32)]
        tiny = [corner(96, 0, 96), corner(97, 0, 96), corner(97, 0, 97)]
        self.assertTrue(skips([wall, tiny]))
        self.assertFalse(skips([road]))
        self.assertFalse(skips([wall, road, tiny]))
        self.assertTrue(skips([road], world.WLIST_TRANS))

    def test_budget_includes_mission_combinations(self):
        fixture = dict(stage=1, cells=2, splits=[(0, 10), (1, 20)],
                       refs=[[0], [0], [1], [2]],
                       banks=[b'x', bytes(240 * world.SECTOR), bytes(241 * world.SECTOR)])
        with patch.object(world, 'visibility', return_value=[{0, 1}]):
            with self.assertRaisesRegex(ValueError, '481 sectors'):
                world.peak_sectors(fixture, b'')


def compile_host(out):
    linker = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
    subprocess.run([
        *shlex.split(os.environ.get('CC', 'cc')), '-std=gnu17', '-O2', '-ffast-math',
        '-fno-strict-aliasing', '-Wall', '-Wextra', '-Werror', '-Wno-unknown-pragmas',
        '-DSHINE_WORLD_TEST', '-DSHINE_SCENERY=1', '-DNONMATCHING',
        '-Isrc', '-Iengine/dc', '-Isdk', '-I' + str(out / 'include'),
        '-I' + str(SHINE / 'include'), '-isystem', 'external/sh4zam/include',
        '-idirafter', 'sdk/include', '-ffunction-sections', '-fdata-sections', linker,
        'tests/shine_world_all.c', 'engine/dc/shine_cache.c', 'engine/dc/shine_stage.c',
        'src/stages/view.c', 'src/stages/distance.c', 'src/stages/range.c',
        'src/stages/benten/ranges.c', SHINE / 'src/core/world.c', SHINE / 'src/pvr/world.c',
        'external/sh4zam/source/sw/shz_xmtrx_sw.c', '-lm', '-o', out / 'banktest'
    ], check=True)


@unittest.skipUnless(IMAGE.is_file() and (FILES / 'STAGECHK.AFS').is_file(),
                     'needs extracted retail program and stage archives')
class StageTests(unittest.TestCase):
    def test_all_districts(self):
        image = IMAGE.read_bytes()
        with tempfile.TemporaryDirectory() as folder:
            out = Path(folder)
            content.generate(out / 'include', image)
            # A boot-only build with extracted archives must use and hash
            # the same banks as a disc build.
            with (patch.dict(os.environ, {'GDI': ''}), patch.object(gcc, 'OUT', out),
                  patch.object(gcc, 'SHINE_SCENERY', '1')):
                digest = gcc.generate_worlds(out / 'include', False)
            self.assertEqual(digest, assets.file_hash(out / 'STAGECHK.AFS'))
            afs = (out / 'STAGECHK.AFS').read_bytes()
            self.assertTrue(afs.startswith((FILES / 'STAGECHK.AFS').read_bytes()))
            compile_host(out)
            for stage, spec in world.STAGE_SPECS.items():
                cells = list(world.visibility(stage, image))
                def record(c, alt, frame=0):
                    others = sorted(cells[c] - {c})
                    return ' '.join(map(str, (c, alt, frame, len(others), *others)))

                rows = [record(c, alt) for alt in (0, 1, 0) for c in range(len(cells))]
                if stage == 1 and 'SHINE_CAMERAS' in os.environ:
                    for v in json.loads(Path(os.environ['SHINE_CAMERAS']).read_text()):
                        params = [v['sx'], v['sy'], *v['V'], *v['eye']]
                        rows.append(record(v['cell'], 0, v['time']) + ' ' +
                                    ' '.join(map(str, params)))
                with self.subTest(stage=stage):
                    subprocess.run([out / 'banktest', out / 'STAGECHK.AFS',
                                    str(stage), FILES / spec['afs']],
                                   text=True, input='\n'.join(rows), check=True)


if __name__ == '__main__':
    unittest.main()
