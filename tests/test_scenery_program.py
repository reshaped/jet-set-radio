"""Mixed CS and UVN programs, vertex bounds and the per-stage directory."""
from collections import Counter
from pathlib import Path
from struct import pack
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path('tools').absolute()))
import scenery_program as program


END = pack('<H', 255)
TEXTURE = pack('<HH', 0x3408, 7)
TRI = (0, 1, 2)
QUAD = (0, 1, 2, 3)


def vertices(kind=41, count=5, base=0):
    size = {34: 3, 35: 4, 41: 6, 42: 7}[kind] * count
    return pack('<4H', kind, size + 1, base, count) + bytes(4 * size) + pack('<I', 255)


def strip(*strips, flags=0, kind=65):
    body = pack('<H', len(strips))
    for indices in strips:
        body += pack('<h', -len(indices))
        for index in indices:
            body += pack('<H', index) if kind == 64 else pack('<Hhh', index, -256, 1024)
    if len(body) % 4:
        body += bytes(2)
    return pack('<HH', flags << 8 | kind, len(body) // 2) + body


class SceneryPrograms(unittest.TestCase):
    def test_runs_keep_source_indices_and_strip_offsets(self):
        v = vertices()
        first = pack('<HH', 0x2513, 4) + bytes(8) + TEXTURE
        second = pack('<HH', 0x2517, 6) + bytes(12)
        a = strip(QUAD, QUAD, flags=2)
        b = strip(TRI, QUAD)
        c = strip((0, 1, 2, 3, 4))
        data = v + first + a + second + b + c + TEXTURE + strip(TRI, flags=8) + END
        runs = program.decode(data, 0, len(v))
        self.assertEqual([r.op for r in runs], [0x36, 0x08, 0, 0x90])
        self.assertEqual([r.flags for r in runs], [2, 0, 0, 8])
        self.assertEqual(runs[0].offset, len(v + first))
        self.assertEqual(runs[1].offset, len(v + first + a + second))
        self.assertEqual(runs[1].strips, (TRI, QUAD))
        for n in range(len(data)):
            self.assertIsNone(program.decode(data[:n], 0, len(v)))

    def test_material_sizes_and_mixed_runs(self):
        v = vertices()
        for kind, size in enumerate((2, 2, 4, 2, 4, 4, 6), 17):
            with self.subTest(kind=kind):
                material = pack('<HH', 0x2500 | kind, size) + bytes(2 * size)
                a = strip(QUAD, kind=64)
                b = TEXTURE + strip(QUAD)
                c = strip(TRI, QUAD, kind=64)
                runs = program.decode(v + material + a + b + c + END, 0, len(v))
                self.assertEqual([r.op for r in runs], [0x40 | (size + 2), 0x30, 0xc0])
                self.assertEqual(runs[0].strips, (QUAD,))
                self.assertEqual(runs[2].strips, (TRI, QUAD))
                self.assertEqual(runs[2].offset, len(v + material + a + b))

    def test_supported_lists_and_index_bounds(self):
        for kind in (34, 35, 41, 42):
            for n in (1, 512, 513, program.RUN_POINTS):
                v = vertices(kind, n)
                for index, valid in ((n - 1, True), (n, False)):
                    data = v + strip((0, 0, index)) + END
                    with self.subTest(kind=kind, count=n, index=index):
                        self.assertEqual(program.decode(data, 0, len(v)) is not None, valid)

    def test_bad_vertex_headers(self):
        v = vertices()
        for bad in (vertices(count=0), vertices(count=program.RUN_POINTS + 1), vertices(base=1),
                    pack('<H', 32) + v[2:], v[:2] + bytes(2) + v[4:], v[:-4] + bytes(4)):
            self.assertIsNone(program.decode(bad + strip(TRI) + END, 0, len(bad)))
        data = v + strip(TRI) + END
        for vertex, polygon in ((-4, len(v)), (0, -4), (2, len(v)), (0, len(v) + 2)):
            self.assertIsNone(program.decode(data, vertex, polygon))

    def test_unknown_or_damaged_commands_reject_the_whole_list(self):
        v = vertices()
        tri = strip(TRI)
        for bad in (strip(), strip((0, 1)), strip(TRI, flags=0x40),
                    strip(TRI, flags=0x80), strip(TRI, flags=0x80, kind=64),
                    strip((0, 1, 5), kind=64), strip(TRI, flags=0x40, kind=64),
                    TEXTURE + TEXTURE + tri, pack('<HH', 19, 6) + bytes(12) + tri,
                    pack('<H', 66) + tri[2:], pack('<H', 64) + tri[2:],
                    tri[:4] + pack('<H', 0x4001) + tri[6:],
                    tri[:-2] + pack('<H', 3), tri[:2] + bytes(2) + tri[4:]):
            with self.subTest(chunk=bad.hex()):
                self.assertIsNone(program.decode(v + tri + bad + END, 0, len(v)))

    def test_shared_list_must_fit_every_vertex_buffer(self):
        a, b = vertices(count=4), vertices(count=3)
        first = len(a + b)
        second = first + len(strip(QUAD)) + 4
        data = a + b + strip(QUAD) + END + bytes(2) + strip(TRI) + END
        pairs = Counter({(len(a), second): 1, (0, first): 8, (0, second): 1})
        self.assertEqual(list(program.programs(1, data, pairs)),
                         [(first, b'\xa0'), (second, b'\x80')])
        pairs[len(a), first] = 1
        self.assertEqual(list(program.programs(1, data, pairs)), [(second, b'\x80')])

    def test_directory_shares_suffixes_and_leaves_overflow_to_ninja(self):
        stages = {6: [(0x80, b'\xa0')], 1: [(0x100, b'\x10\x20\xa0'), (0x80, b'\xa0')]}
        with patch.object(program, 'PROGRAM_BYTES', 3):
            stages[2] = [(0x40, b'\xc0')]
            lines, size = program.emit(stages)
        self.assertEqual(size, 3 + 3 * 4 + 7 * 8)
        self.assertIn('    0x10, 0x20, 0xa0,', lines)
        self.assertEqual(lines.count('    0x00020001U,'), 2)
        self.assertIn('    0x00040000U,', lines)
        self.assertIn('    [0] = {draw_keys + 0, 2},', lines)
        self.assertIn('    [5] = {draw_keys + 2, 1},', lines)
        lines, size = program.emit({})
        self.assertEqual(size, 0)
        self.assertIn('    {draw_keys, 0},', lines)

    def test_directory_reaches_past_four_kib(self):
        # Every command list ends on an odd byte boundary. None of the
        # single-command lists may be displaced by a long prefix.
        entries = [(4 * i, bytes([i // 64, i % 64, 0x80])) for i in range(1100)]
        entries.append((0x2000, b'\xa0'))
        lines, _ = program.emit({1: entries})
        self.assertIn('    [0] = {draw_keys + 0, 1101},', lines)
        self.assertIn(f'    0x{(0x2000 << 10) | 2200:08x}U,', lines)


if __name__ == '__main__':
    unittest.main()
