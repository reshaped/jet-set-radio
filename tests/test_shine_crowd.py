"""Crowd compiler fixtures and optional US archive integration tests."""
import struct
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import shine_bounds as bounds
from shine_crowd import (BANK_BASE, BANKS, END_JOINT, LOCAL, NEW_PAINT, UVN, Body,
                         Unsupported, assets, bake, clips, compile_clips,
                         compile_bounds, compile_models, emit, emit_clips, paint)


def fixture():
    data = bytearray(1024)
    for i, count in enumerate((3, 1)):
        obj, mesh, vertex, poly = (x + 512 * i for x in (0, 64, 96, 224))
        struct.pack_into('<4xI36xI', data, obj, BANK_BASE + mesh,
                         0 if i else BANK_BASE + 512)
        struct.pack_into('<II', data, mesh, BANK_BASE + vertex, BANK_BASE + poly)
        struct.pack_into('<4H', data, vertex, 41 | (i << 15), count * 6 + 1, 0, count)
        struct.pack_into('<I', data, vertex + 8 + count * 24, 255)
        struct.pack_into('<20h', data, poly, 8, 2, 0x2511, 2, -1, -1,
                         0x641, 11, 1, 3 if i == 0 else -3,
                         0, -1, 1, 1, 32, 0, 2, 256, 0, 255)
    return data


class CrowdTest(unittest.TestCase):
    def test_baked_paints(self):
        self.assertEqual(paint(0x2511, 0xff112233, 0x40003408, True),
                         (0x94000000, 0x1a400, 1, 1, (255, 17, 34, 51)))
        self.assertEqual(paint(0x111, 0x80abcdee, 0, False),
                         (0x04000000, 0, 0, 0, (128, 171, 205, 238)))
        self.assertEqual(paint(0x3f11, 0, 0x7fffff08, True),
                         (0xfc000000, 0x7bf00, 8192, 1, (0, 0, 0, 0)))

    def test_joints_and_state(self):
        data = fixture()
        b = bake(data, BANK_BASE)
        self.assertEqual([x[0] for x in b.corners], [0, 1, 2, 3, 1, 2])
        self.assertEqual(b.corners[0][2:], (-4, 4))
        self.assertEqual(b.corners[-1][1:], (0xf000, 1024, 0))
        self.assertEqual(len(b.runs), 1)
        self.assertEqual(b.surfaces, ((73, 1, NEW_PAINT | END_JOINT | LOCAL | UVN),
                                      (73, 1, END_JOINT | UVN)))
        self.assertEqual(b.triangles, (2,))
        self.assertEqual(emit([(0, 0, b), (1, 0, b)]).count('_corners[]'), 1)
        data[512 + 226] = 3
        b = bake(data, BANK_BASE)
        self.assertEqual(len(b.runs), 2)
        self.assertEqual(b.triangles, (1, 1))
        self.assertTrue(b.surfaces[1][2] & NEW_PAINT)

    def test_key_layout(self):
        data = bytearray(512)
        # Odd frame count forces alignment between three short arrays.
        for i in range(3):
            start = BANK_BASE + i*56
            struct.pack_into('<4I', data, 176 + i*16, 17, start, start+36, 0)
        ptr = BANK_BASE + 224
        struct.pack_into('<HHI', data, 224, 17, 3, BANK_BASE+176)
        self.assertEqual(clips(data, [ptr, ptr]), ((ptr, 3, 3),))
        for where in [176, 180, 184, 188, 212, 224, 226, 228]:
            bad = bytearray(data)
            bad[where] ^= 1
            self.assertEqual(clips(bad, [ptr]), ())
        with self.assertRaises(ValueError):
            clips(data, [BANK_BASE - 4])
        self.assertEqual(emit_clips(()), ['#define CROWD_CLIP_SLOTS 0U'])

    def test_wrap_and_half_key_envelopes(self):
        self.assertEqual(bounds.half_turn(32766, -32767), 32767)
        self.assertEqual(bounds.half_turn(-32767, 32766), -32768)
        # The arc reaches x=4 only at the half keys. An endpoint-only
        # envelope would miss it. The child also inherits the root scale.
        data = bytearray(96)
        struct.pack_into('<6h', data, 8, 0, 0, -16384, 0, 0, 16384)
        struct.pack_into('<II', data, 36, 0, BANK_BASE + 8)
        rows = bounds.phases(data, BANK_BASE, (BANK_BASE + 48, 1, 2))
        self.assertEqual(len(rows[0]), 4)
        rows.append([(None, bounds.rotation(0, 0, 0))] * 4)
        joints = [(-1, (0, 0, 0), (2, 1, 1), [(0, 0, 0)]),
                  (0, (1, 0, 0), (1, 1, 1), [(1, 0, 0)])]
        self.assertEqual(bounds.envelope(joints, rows), (4, 4, 4, 0))
        with self.assertRaises(ValueError):
            bounds.envelope(joints[:1], rows)

    def test_envelope_union_rounds_out(self):
        self.assertEqual(bounds.pack((1.01, 3, 17.1, 1.5)), (6, 13, 70, 7))
        with self.assertRaises(ValueError):
            bounds.pack((1, 2, 3, 64))
        grouped = bounds.group({0: [(1, 3, 17.1, 4)], 1: [(2, 2, 17.2, 1)]})
        self.assertIs(grouped[0], grouped[1])
        self.assertEqual(grouped[0], ((9, 13, 70, 17),))

    def test_us_banks(self):
        include = assets.OUTPUT.parent / 'include'
        if (assets.RELEASE.region != 'us'
                or not (assets.OUTPUT / 'JETRADIO/ENEMY.AFS').is_file()
                or not (include / 'content/crowd_a_models.inc').is_file()):
            self.skipTest('requires extracted US assets and generated model tables')
        bodies = compile_models(include)
        self.assertEqual(len(bodies), 82)
        self.assertEqual(sum(len(body.runs) for _, _, body in bodies), 184)
        self.assertEqual(sum(len(body.corners) for _, _, body in bodies), 16840)
        self.assertEqual(sum(len(body.surfaces) for _, _, body in bodies), 923)
        banks = compile_clips(include)
        self.assertEqual(list(map(len, banks)), [35] * 4)
        self.assertIn('#define CROWD_CLIP_SLOTS 75U', emit_clips(banks))
        groups = compile_bounds(bodies, banks)
        self.assertEqual(len(groups), 82)
        self.assertEqual(sum(map(len, groups.values())), 2613)
        self.assertLess(sum(map(len, set(groups.values()))) * 4, 3072)
        path = assets.OUTPUT / 'JETRADIO/ENEMY.AFS'
        entries = assets.members(path)
        with path.open('rb') as stream:
            data = []
            for _, number in BANKS:
                stream.seek(entries[number].offset)
                data.append(stream.read(entries[number].size))
        for bank, _, body in bodies:
            # Compare the integer parent walk with a direct traversal of the input.
            def visit(node, chain=()):
                while node:
                    child, sibling = struct.unpack_from('<II', data[bank],
                                                        node-BANK_BASE+44)
                    yield chain + (node,)
                    yield from visit(child, chain + (node,))
                    node = sibling

            path = ()
            saved = {}
            actual = []
            self.assertEqual(len(body.walk), len(body.joints))
            for (src, n), op in zip(body.joints, body.walk):
                slot = op & 3
                self.assertLess(slot, body.depth)
                if slot:
                    if op & 4:
                        path = saved[slot]
                    else:
                        saved[slot] = path
                node = src+12+24*n+24
                flags, = struct.unpack_from('<I', data[bank], node-BANK_BASE)
                self.assertEqual(bool(op & 8), not flags & 4)
                self.assertEqual(bool(op & 16), not flags & 1)
                path += (node,)
                actual.append(path)
            self.assertEqual(actual, list(visit(body.root)))
            # Replay signed strips at the encoded offsets. Check each
            # reservation against the triangles in that exact paint run.
            joint = 0
            totals = []
            for delta, strips, flags in body.surfaces:
                src, n = body.joints[joint]
                blob = data[bank]
                self.assertEqual(body.starts[joint],
                                 struct.unpack_from('<H', blob, src-BANK_BASE+4)[0])
                pos = src-BANK_BASE+2*delta
                attr, size, info = struct.unpack_from('<3H', blob, pos-6)
                self.assertEqual(info, strips)
                self.assertEqual(bool(flags & UVN), attr & 255 == 65)
                step = 2 if attr & 255 == 64 else 6
                end = pos + 2*(size-1)
                if flags & NEW_PAINT:
                    totals.append(0)
                local = True
                for _ in range(strips):
                    length = abs(struct.unpack_from('<h', blob, pos)[0])
                    totals[-1] += length-2
                    pos += 2
                    for _ in range(length):
                        local &= struct.unpack_from('<H', blob, pos)[0] < n
                        pos += step
                self.assertIn(end-pos, (0, 2))
                self.assertEqual(local, bool(flags & LOCAL))
                joint += bool(flags & END_JOINT)
            self.assertEqual(joint, len(body.joints))
            self.assertEqual(tuple(totals), body.triangles)
            self.assertEqual(len(totals), len(body.runs))
            count = sum(n for _, n in body.joints)
            self.assertTrue(0 < body.clip_count <= count <= 128)
            self.assertLess(max(corner[0] for corner in body.corners), count)
            self.assertEqual(body.corners[-1][1], 0xf000)
            for start, *_ in body.runs[1:]:
                self.assertEqual(body.corners[start-1][1], 0xf000)

    def test_reject_broken_graph_and_data(self):
        for where, value in ((44, BANK_BASE), (64, BANK_BASE + 2048)):
            data = fixture()
            struct.pack_into('<I', data, where, value)
            with self.assertRaises(ValueError):
                bake(data, BANK_BASE)
        for where, value in ((96, 35), (242, 2), (244, 5), (246, 8192)):
            data = fixture()
            struct.pack_into('<H', data, where, value)
            with self.assertRaises(Unsupported):
                bake(data, BANK_BASE)


if __name__ == '__main__':
    unittest.main()
