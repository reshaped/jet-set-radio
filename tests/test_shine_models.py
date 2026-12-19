"""Exercise the zero-copy model compiler and its archive bindings."""
import struct
import sys
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import shine_models as sm


def fixture(base=0x8ca00000):
    p, v, mesh = 16, 80, 128
    data = bytearray(mesh + 76)
    struct.pack_into('<32h', data, p, 0x0913, 4, -1, -1, -1, -1, 8, 2,
                     0x0b41, 12, 1, -3, 0, 256, 0, 2, -1, 0, 1, 0, 0, 0,
                     0x0940, 6, 1, 3, 0, 2, 1, 0, 255, 0)
    struct.pack_into('<4H', data, v, 34, 10, 0, 3)
    struct.pack_into('<I', data, mesh - 4, 255)
    struct.pack_into('<II20xI', data, mesh, v + base, p + base, mesh + base)
    return data


def volume():
    p, v, mesh = 16, 48, 108
    data = bytearray(mesh + 76)
    struct.pack_into('<16h', data, p, 58, 12, 2, 4, 0, 1, 2, 3,
                     4, 2, 3, 0, 1, 0, 255, 0)
    struct.pack_into('<4H', data, v, 34, 13, 0, 4)
    struct.pack_into('<I', data, mesh - 4, 255)
    struct.pack_into('<II20xI', data, mesh, v, p, mesh)
    return data


def shadow_example():
    catalog = sm.Catalog()
    catalog.add('volume', 0, volume())
    return catalog


def triangles(points=((-2, -2, 15), (2, -2, 15), (-2, 2, 15), (2, 2, 20))):
    p, v, mesh = 20, 44, 104
    data = bytearray(mesh + 76)
    struct.pack_into('<12H', data, p, 56, 8, 2, 0, 1, 2, 1, 3, 2, 0, 255, 0)
    struct.pack_into('<4H', data, v, 34, 13, 0, 4)
    for i, point in enumerate(points):
        struct.pack_into('<3f', data, v + 8 + 12*i, *point)
    struct.pack_into('<I', data, mesh - 4, 255)
    struct.pack_into('<II20xI', data, mesh, v, p, mesh)
    return data


def example():
    catalog = sm.Catalog()
    catalog.add('example', 0, fixture())
    return catalog


class ModelCompilerTest(unittest.TestCase):
    def test_inline_index_and_relocation(self):
        catalog = example()
        runs = [sm.Run(32, 3, 1, 8, sm.MATERIAL | sm.TEXTURE | sm.LOCAL | 1),
                sm.Run(10, 3, 1, 0, sm.LAST | sm.LOCAL)]
        self.assertEqual(catalog.runs, runs)
        self.assertEqual(catalog.tags, {'example': [(126, 0x8000)]})
        raw = fixture(0)
        catalog.add('other', 2048, raw)
        self.assertEqual(catalog.runs, runs)
        tagged = catalog.tagged('other', bytes(2048) + raw)
        self.assertEqual(tagged[2048:2048+126], raw[:126])
        self.assertEqual(tagged[2048+128:], raw[128:])
        self.assertEqual(struct.unpack_from('<I', tagged, 2048+124), (0x800000ff,))
        self.assertEqual(raw[124:128], sm.END)
        with self.assertRaisesRegex(ValueError, 'changed'):
            catalog.tagged('other', tagged)

    def test_active_fields_never_baked(self):
        data = fixture()
        data[20] ^= 10   # diffuse
        data[30] ^= 1    # texture number
        data[42] ^= 1    # U
        c = sm.Catalog()
        c.add('example', 0, data)
        self.assertEqual(c.digest(), example().digest())
        data[40] = 3     # cross-joint index
        c.add('joint', 0, data)
        self.assertFalse(c.runs[-2].mode & sm.LOCAL)
        self.assertTrue(c.runs[-1].mode & sm.LOCAL)
        self.assertEqual(c.tags['joint'], [(126, 0x8002)])

    def test_instruction_ranges(self):
        runs = [sm.Run(32, n, 1, 8, 1) for n in (255, 256, 1000, 65535)]
        catalog = sm.Catalog(runs=runs)
        ops, code = catalog.instructions()
        self.assertEqual(len(ops), 4)
        for (_, lo, op), r in zip(code, runs, strict=True):
            self.assertEqual(list(ops)[op][0] + lo, r.corners)
        catalog.runs = [sm.Run(32, 3, 1, n // 128, n % 128) for n in range(257)]
        with self.assertRaisesRegex(ValueError, '8-bit'):
            catalog.emit()

    def test_invalid_or_dynamic_lists_stay_untagged(self):
        for at, value in ((16, 0x0910), (18, 65535), (32, 0x0943), (34, 10),
                          (36, 0x4001), (38, 2), (38, 0x8000), (76, 3),
                          (80, 0x24), (82, 4), (124, 0), (126, 0x8000),
                          (128, 23), (132, 79), (156, 9)):
            with self.subTest(offset=at, value=value):
                data = fixture()
                struct.pack_into('<H', data, at, value)
                catalog = sm.Catalog()
                catalog.add('sample', 0, data)
                self.assertFalse(catalog.tags)
        data = fixture()
        for end in range(len(data)):
            self.assertFalse(list(sm.surfaces(data[:end])))

    def test_contours(self):
        c = shadow_example()
        self.assertEqual(c.tags, {'volume': [(106, 0x4000)]})
        self.assertEqual(next(iter(c.contours)), (4, 12, 2, (
            (0, 1, 2, 1, 3, 2), (1, 3, 2, 2, 3, 0),
            (2, 3, 0, 3, 1, 0), (3, 1, 0, 0, 1, 2))))
        c.add('another', 0, volume())
        self.assertEqual((len(c.contours), c.contour_count), (1, 2))
        raw = volume()
        for at, value in ((18, 11), (20, 1), (22, -4), (24, 1),
                          (24, -1), (26, 4), (44, 254), (52, 1)):
            with self.subTest(offset=at, value=value):
                damaged = bytearray(raw)
                struct.pack_into('<h', damaged, at, value)
                c.add('damaged', 0, damaged)
                self.assertNotIn('damaged', c.tags)

    def test_triangle_volumes(self):
        c = sm.Catalog()
        data = triangles()
        c.add('flat', 0, data)
        self.assertEqual(c.tags['flat'], [(102, 0x2000)])
        self.assertEqual(next(iter(c.volumes)), (4, 2, (-2, -2, 15), (2, 2, 20), ()))
        for at, value in ((22, 7), (24, 1), (24, 0x4002), (26, 4), (40, 0),
                          (48, 1), (54, 0x7f80), (58, 0x7fc0), (62, 0xce80)):
            with self.subTest(offset=at, value=value):
                bad = bytearray(data)
                struct.pack_into('<H', bad, at, value)
                c.add('damaged', 0, bad)
                self.assertNotIn('damaged', c.tags)
        c.add('slanted', 0, triangles(((0, 0, 1), (1, 1, 0), (25, 1, 26), (26, 0, 25))))
        self.assertIn('#define MODEL_BOXES 1U', c.emit_contours())

    def test_stage_checks_bindings(self):
        c = example()
        with tempfile.TemporaryDirectory() as tmp, patch.object(sm, 'compile_archives', return_value=c):
            dest = Path(tmp) / 'out'
            with self.assertRaisesRegex(ValueError, 'bindings differ'):
                list(sm.stage(dest, None, 'wrong'))
            self.assertFalse(dest.exists())

    def test_us_inventory(self):
        assets = sm.assets
        if assets.RELEASE.region != 'us' or not all(
                (assets.OUTPUT / name).is_file() for name in assets.checksums(assets.MANIFEST)
                if name.endswith('.AFS')):
            self.skipTest('requires all US archives')
        catalog = sm.compile_archives()
        self.assertEqual(catalog.skipped, 0)
        self.assertEqual(len(catalog.tags), 63)
        self.assertEqual(sum(map(len, catalog.tags.values()))
                         - catalog.volume_count - catalog.contour_count, 34188)
        self.assertEqual(catalog.contour_count, 1768)
        self.assertEqual((catalog.volume_count, len(catalog.volumes)), (169, 158))
        self.assertEqual(sum(bool(entry[-1]) for entry in catalog.volumes), 15)
        self.assertEqual(len(catalog.contours), 178)
        self.assertEqual(sum(len(k[3]) for k in catalog.contours), 2512)
        self.assertEqual(len(catalog.skaters), 16)
        self.assertEqual(len(set(p.distance for p in catalog.skaters)), 16)
        bodies = [b for pair in catalog.skaters for b in pair.bodies]
        self.assertEqual(len(bodies), 32)
        self.assertEqual(sum(map(len, bodies)), 598)
        self.assertEqual(sum(len(j.runs) for body in bodies for j in body), 1465)
        for pair in catalog.skaters:
            for body in pair.bodies:
                for j in body:
                    self.assertTrue(j.flags & sm.shine_skaters.BATCH)
                    self.assertLessEqual(j.first, j.end)
                    self.assertLessEqual(j.end, j.count)
                    self.assertLessEqual(j.outline + j.count - j.end + j.first,
                                         pair.positions)
                    for k, (count, paint) in enumerate(j.runs):
                        run = catalog.runs[j.program+k]
                        self.assertEqual(count, run.strips)
                        self.assertLess(paint, 2 * sm.shine_skaters.MAX_PAINTS)
                        self.assertEqual(bool(run.mode & sm.LAST), k+1 == len(j.runs))
        ops, code = catalog.instructions()
        self.assertLess((len(ops) + len(code)) * 4, 64 * 1024)
        kinds = list(ops)
        for (back, lo, op), r in zip(code, catalog.runs, strict=True):
            extra, prefix, mode = kinds[op]
            self.assertEqual((back, extra + lo, prefix, mode),
                             (r.back, r.corners, r.prefix, r.mode))
        for name, tags in catalog.tags.items():
            offsets = [o for o, _ in tags]
            self.assertEqual(offsets, sorted(set(offsets)), name)
            raw = (assets.OUTPUT / name).read_bytes()
            tagged = catalog.tagged(name, raw)
            shapes = list(catalog.volumes)
            for offset, tag in tags:
                self.assertEqual(struct.unpack_from('<HH', tagged, offset - 2), (255, tag))
                if tag & 0xe000 == sm.VOLUME_TAG:
                    n, _, low, high, box = shapes[tag ^ sm.VOLUME_TAG]
                    points = struct.iter_unpack('<3f', raw[offset-2-12*n:offset-2])
                    for point in points:
                        for lo, v, hi in zip(low, point, high):
                            self.assertLessEqual(lo, v)
                            self.assertGreaterEqual(hi, v)
                        if box:
                            cx, cy, cz, a, b, dy, c, d = box
                            x, y, z = point[0]-cx, point[1]-cy, point[2]-cz
                            det = a*d - b*c
                            self.assertLess(abs(y), dy)
                            self.assertLess(abs(x*d - z*c), det)
                            self.assertLess(abs(z*a - x*b), det)
                struct.pack_into('<H', tagged, offset, 0)
            self.assertEqual(tagged, raw)


if __name__ == '__main__':
    unittest.main()
