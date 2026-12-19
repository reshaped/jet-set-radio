"""Check the ordered placement bounds and the stage loops' skip decisions."""
import os
from pathlib import Path
import shutil
from struct import pack_into
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path('tools').absolute()))
import scenery_cells as cells


def fixture():
    points = [(0, 0, 20), (10, 0, 20), (0, 0, -300),
              (10, 0, -300), (800, 0, 20), (815, 0, 20)]
    data = bytearray(0x500)
    for i, point in enumerate(points):
        pos = 0x100 + 40 * i
        pack_into('<i3f', data, pos, 0, *point)
        pack_into('<i3f12x3f', data, 0x300 + 52 * i, 0, *point, -2, 4, .5)
    pack_into('<i', data, 0x100 + 40 * len(points), -2)
    pack_into('<i', data, 0x300 + 52 * len(points), -2)
    return data


def bake(data, key=(5, 0)):
    offset = 0x300 if key in cells.SCALED else 0x100
    bounds = {0: (cells.Sphere((0, 0, 0), 1, 3, key in cells.SCALED),)}
    if key in cells.SHADOWS:
        bounds = {0: (cells.Sphere((0, 0, 0), 0, 6),)}
    elif key == (2, 2):
        bounds = {0: (cells.Sphere((0, 0, 0), 0, 3),)}
    bounds[99] = None
    return cells.bake_row(data, key, 1, cells.BASE + offset, 1, bounds)


class SceneryCells(unittest.TestCase):
    def test_spans(self):
        data = fixture()
        row = bake(data)
        self.assertEqual(row.blocks[0], (5, 0, 20, 5, 2, 8, 1))
        self.assertEqual([block[4] for block in row.blocks], [2, 2, 2])
        self.assertEqual(bake(data, (1, 5)).checksum, row.checksum)
        self.assertEqual(bake(data, (2, 0)).blocks[0][5:7], (17, 4))
        self.assertEqual(bake(data, (2, 2)).blocks[0][5:7], (17, 0))
        pack_into('<i', data, 0x100 + 40, 99)
        self.assertEqual(bake(data).blocks[1][5], cells.NO_SPHERE)
        self.assertEqual(bake(data).blocks[0][4], 1)

    def test_bad_rows(self):
        data = fixture()
        self.assertIsNone(bake(data[:0x100 + 40 * 6]))
        self.assertIsNone(cells.bake_row(data, (1, 5), 1, cells.BASE + 0x102, 1, {}))
        pack_into('<f', data, 0x300 + 36, float('nan'))
        self.assertIsNone(bake(data, (2, 0)))
        pack_into('<f', data, 0x104, float('inf'))
        self.assertIsNone(bake(data))
        self.assertEqual(cells.collect(b'', b'', 7), [])

    def test_direct_slots(self):
        data = fixture()
        pack_into('<i', data, 0x100, -1)
        pack_into('<i12x3i', data, 0x128, 99, 0, -1, 0)
        pack_into('<i12x3i', data, 0x150, 0, 1, -1, 0)
        self.assertEqual(bake(data).placements, (65535, 99 | 512, 1024, 0, 0, 0))
        self.assertEqual(bake(data, (1, 5)).placements, ())
        pack_into('<3f', data, 0x300 + 28, 1, 1, 1)
        self.assertEqual(bake(data, (2, 0)).placements, (0, 2048, 2048, 2048, 2048, 2048))
        pack_into('<i', data, 0x100, 512)
        self.assertIsNone(bake(data))

    def test_square_object(self):
        data = fixture()
        pack_into('<i', data, 0x128, -2)
        row = bake(data, (6, 1))
        self.assertEqual(row.placements, (0,))
        self.assertEqual(row.blocks, ())
        entries = {e.name: e for e in cells.stage_entries()}
        models = entries['stage6_group1_models']
        self.assertEqual(models.count, 2)
        self.assertEqual(models.address + 16, entries['stage6_group2_models'].address)

    def test_override_directory(self):
        image = bytearray(0x400)
        addresses = [cells.BASE + i * 40 for i in range(71)]
        ids = (5, 39, 11, 13, 22, 23)
        for i, cell in enumerate(ids):
            pack_into('<4I', image, 128 + i * 16, 0, cell, addresses[cell] + 4096, addresses[cell])
        self.assertEqual(list(cells.overrides(image, 3, {}, addresses)),
                         [(cell, addresses[cell] + 4096) for cell in ids])
        pack_into('<I', image, 128 + 5 * 16 + 12, 0)
        with self.assertRaises(ValueError):
            list(cells.overrides(image, 3, {}, addresses))

    def test_bounds_require_fixed_nodes(self):
        data = bytearray(0x100)
        pack_into('<II', data, 0, 0x17, cells.BASE + 64)
        pack_into('<II4f', data, 64, cells.BASE + 96, 0, 3, 4, 0, 1)
        pack_into('<4H6fI', data, 96, 34, 7, 0, 2, -3, 0, 0, 0, 4, 0, 255)
        self.assertEqual(cells.model_bound(data, cells.BASE, False), (cells.Sphere((3, 4, 0), 1),))
        self.assertEqual(cells.model_bound(data, cells.BASE, True), (cells.Sphere((0, 0, 0), 0, 5),))
        data[128] = 0
        self.assertIsNone(cells.model_bound(data, cells.BASE, True))
        for pointer in (44, 48):
            data[pointer] = 1
            self.assertIsNone(cells.model_bound(data, cells.BASE, True))
            data[pointer] = 0

    def test_easy_object_box(self):
        data = bytearray(256)
        pack_into('<II', data, 0, 0x17, cells.BASE + 64)
        pack_into('<II', data, 64, cells.BASE + 96, cells.BASE + 160)
        pack_into('<4H', data, 96, 35, 13, 0, 3)
        for i, point in enumerate(((-3, 0, 0), (0, 4, 0), (0, 0, 12))):
            pack_into('<3fI', data, 104 + 16 * i, *point, 0xffffffff)
        pack_into('<I', data, 152, 255)
        pack_into('<9H', data, 160, 64, 6, 1, 3, 0, 1, 2, 0, 255)

        def bound():
            return cells.model_bound(data, cells.BASE, False, True, object_draw=True)

        self.assertEqual(bound(), (cells.Sphere((0, 0, 0), 0, 13),))
        for pointer in (44, 48):
            data[pointer] = 1
            self.assertIsNone(bound())
            data[pointer] = 0
        data[176:194] = data[160:178]
        self.assertIsNone(bound())

    def test_child_radius_and_sibling(self):
        base = cells.BASE
        data = bytearray(256)
        pack_into('<II3f3i3fII', data, 0, 2, base + 192, 30, 0, 0,
                  0, 0, 0, 2, 2, 2, base + 64, base + 128)
        pack_into('<II', data, 64, 23, base + 192)
        pack_into('<II', data, 128, 23, base + 192)
        pack_into('<4f', data, 200, 3, 4, 0, 5)
        parent, child, sibling = cells.model_bound(data, base, False, True)
        self.assertEqual(parent, cells.Sphere((36, 8, 0), 10, scaled=True))
        self.assertEqual(child, cells.Sphere((36, 8, 0), 5))
        self.assertEqual(sibling, cells.Sphere((3, 4, 0), 5, scaled=True))
        # A placement stretching the whole model affects top-level radii only.
        turn = ((0, 0, 0), (0, 16384, 0), (2, 1, 1))
        self.assertAlmostEqual(cells.transform(child, *turn).center[2], -72)
        self.assertEqual(cells.transform(child, *turn).radius, 5)
        self.assertEqual(cells.transform(parent, *turn).radius, 20)
        pack_into('<I', data, 48, base)
        self.assertIsNone(cells.model_bound(data, base, False))

    def test_budget(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            row = bake(fixture())
            size = 4 * len(cells.GROUPS) + 2 * (row.cell + 1) + 16 + 12 * len(row.blocks) + 2 * row.count
            self.assertEqual(cells.write(root, [row], size), size)
            self.assertEqual(cells.write(root, [row], size - 1), 0)
            empty = (root/'cells.inc').read_bytes()
            self.assertEqual(cells.write(root, [], 0), 0)
            self.assertEqual((root/'cells.inc').read_bytes(), empty)

    def test_reactive_prop(self):
        strip = '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections'
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder)/'prop_draw'
            subprocess.run(['cc', '-std=gnu17', '-O2', '-ffunction-sections', strip,
                            '-DDREAMCAST', '-DNONMATCHING', '-DSHINE_SCENERY=1',
                            '-DNINJA_ZAM_H', '-DZAM_INLINE=static inline', '-D_nj_matrix_flag_=0',
                            '-isystem', 'external/sh4zam/include', '-include', 'sh4zam/shz_xmtrx.h',
                            '-Isrc', '-Iengine/dc', '-idirafter', 'sdk/include', 'tests/prop_draw.c',
                            'src/stages/prop_anchor.c', 'src/stages/reactive_prop_draw.c',
                            'src/stages/reactive_prop_command.c', 'engine/dc/props.c',
                            '-o', exe], check=True)
            subprocess.run([exe], check=True)


if __name__ == '__main__':
    unittest.main()
