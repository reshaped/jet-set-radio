"""Bake the two bodies of a relocatable PLAY file, including cross-joint references."""
import struct
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import shine_models as sm
import shine_skaters as ss

PLAYER = 'JETRADIO/PLAYER.AFS'
ROOT = 2048
DELTA = 4096
MESH = 560
P = 216
V = 260


def fixture(extra=False):
    """One head with ten outline slots and two lit slots in each body."""
    data = bytearray(2 * DELTA)
    struct.pack_into('<4sII', data, 0, b'PLAY', 0, 12)
    struct.pack_into('<4xI28xI', data, 12, ROOT, ROOT + DELTA)
    for base in (0, DELTA):
        nodes = [base + ROOT + i*52 for i in range(20)]
        nodes[11] = base + MESH + 24
        if extra:
            nodes[12] = base + 1024 + 24
        for item, child in zip(nodes, nodes[1:]):
            struct.pack_into('<I', data, item + 44, child)
        for mesh in ([MESH, 1024] if extra else [MESH]):
            v = base + mesh - 300
            p = v - 44
            offset = 0 if mesh == MESH else 12
            struct.pack_into('<22h', data, p, 0x0911, 2, -1, -1, 8, 2, 0x0241,
                             12, 1, -3, 10, 256, 0, 11, -1, 0, offset+10, 0, 0, 0, 255, 0)
            struct.pack_into('<4H', data, v, 41, 73, offset, 12)
            struct.pack_into('<3f', data, v+8, 1/3, -1/3, 4)
            struct.pack_into('<I', data, base+mesh-4, 255)
            struct.pack_into('<II20xI', data, base+mesh, v, p, base+mesh)
    return data


def build(data):
    c = sm.Catalog()
    c.add(PLAYER, 2048, data)
    return c


class SkaterCompilerTest(unittest.TestCase):
    def test_both_poses_share_slots(self):
        plan, = build(fixture()).skaters
        self.assertEqual((plan.distance, plan.positions), (DELTA, 10))
        a, b = [body[0] for body in plan.bodies]
        self.assertEqual((a.back, a.offset, a.count, a.first, a.end, a.box),
                         (ROOT - MESH, 0, 12, 10, 12, (0, -1366, 0, 1366, 0, 16384)))
        self.assertEqual((a.flags, b.flags), (ss.BATCH | ss.HEAD | ss.GATHER,
                                             ss.BATCH | ss.HEAD))
        self.assertEqual(a.runs, [(1, 0)])
        self.assertEqual(b.runs, a.runs)
        self.assertIn('SkaterRun skater_runs[]', ss.emit([plan]))
        self.assertNotIn('BODY_CORNERS', ss.emit([plan]))
        self.assertEqual(ss.emit([]), '#define SKATER_PAIRS 0U\n')

    def test_joint_ownership_and_outline_sharing(self):
        data = fixture(extra=True)
        # Joint 12 uses head vertex 0, so it cannot be promoted on its own.
        # That read also means the head has no unlit prefix left.
        struct.pack_into('<H', data, 1024 - 300 - 44 + 20, 0)
        plan, = build(data).skaters
        head, part = plan.bodies[0]
        self.assertEqual((head.first, head.end), (0, 12))
        self.assertTrue(part.flags & ss.HEAD)
        self.assertTrue(part.flags & ss.GATHER)
        self.assertEqual(plan.positions, 10)
        self.assertEqual(len(part.runs), 1)
        self.assertEqual(plan.bodies[1][0].outline, part.outline)
        self.assertFalse(plan.bodies[1][0].flags & ss.GATHER)

    def test_changes_do_not_alias(self):
        raw = fixture()
        raw[DELTA + P + 22] ^= 1
        raw[DELTA + V + 8] ^= 1
        plan, = build(raw).skaters
        self.assertEqual(plan.positions, 20)
        self.assertNotEqual(build(raw).digest(), build(fixture()).digest())

    def test_invalid_pose_falls_back_for_both(self):
        for at, value in ((8, 13), (16, 0), (48, ROOT), (ROOT+44, ROOT),
                          (ROOT+44, 0), (DELTA+ROOT+44, len(fixture())),
                          (MESH + 28, MESH + 4), (MESH-4, 0), (V+4, 1023),
                          (P+20, 12), (V+8, 0x7fc00000), (V+8, 0x41000000)):
            with self.subTest(at=at):
                data = fixture()
                struct.pack_into('<I', data, at, value)
                self.assertFalse(build(data).skaters)
        self.assertIsNone(ss.compile_pair(fixture(), {}))
        self.assertIsNone(ss.compile_pair(b'PLAY', {}))


if __name__ == '__main__':
    unittest.main()
