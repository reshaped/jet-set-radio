"""Plan the two live, relocatable PLAY bodies for the cel renderer.

The immutable records describe destinations in one workspace shared between
the skating and graffiti poses. The console binds each packed strip stream in
place and gathers the XYZ streams for the active pair. It never needs to discover
joint ownership, material groups, bounds or lit ranges.
"""
from __future__ import annotations

from dataclasses import dataclass, field
import math
import struct

# Joint flags. Keep in sync with the SkaterJoint and SkaterRun readers.
HEAD, BATCH, GATHER = 1, 2, 4
UNLIT = 16
MAX_PAINTS, MAX_POINTS, HEAD_NODE, NODE_COUNT = 16, 1024, 11, 20
OUTLINE_MIN = 10


class Unsupported(Exception):
    """Leave an unrecognized body on the general model programs."""


@dataclass
class Joint:
    back: int
    program: int
    offset: int
    count: int
    box: tuple
    flags: int
    points: bytes
    runs: list = field(default_factory=list)
    first: int = 0
    end: int = 0
    outline: int = 0


@dataclass
class Pair:
    distance: int
    bodies: list = field(default_factory=list)
    outlines: dict = field(default_factory=dict)
    positions: int = 0

    def outline(self, joint):
        head, tail = joint.first, joint.count - joint.end
        size = max(head, tail)
        if size < OUTLINE_MIN:
            joint.first, joint.end = 0, joint.count
            return
        if head > tail:
            joint.end = joint.count
            start = 0
        else:
            joint.first = 0
            start = joint.end
        key = b''.join(joint.points[p:p+12]
                       for p in range(24*start, 24*(start+size), 24))
        if key not in self.outlines:
            joint.flags |= GATHER
            self.outlines[key] = self.positions
            self.positions += size
            if self.positions > 65535:
                raise Unsupported
        joint.outline = self.outlines[key]


def bounds(points):
    """Outward rounding makes a conservative AABB of six signed halfwords."""
    axes = list(zip(*struct.iter_unpack('<3f12x', points)))
    if not all(abs(f) < 7.999 for axis in axes for f in axis):
        raise Unsupported
    return tuple(math.floor(min(a) * 4096) for a in axes) + tuple(
        math.ceil(max(a) * 4096) for a in axes)


def bake_body(data, root, programs, pair):
    visited, owners, paints, joints = set(), {}, {}, []

    def walk(node):
        while node:
            if (node & 3 or node + 52 > len(data) or node in visited or
                    len(visited) == NODE_COUNT):
                raise Unsupported
            visited.add(node)
            mesh, child, node = struct.unpack_from('<4xI36xII', data, node)
            if mesh:
                yield len(visited) - 1, mesh
            yield from walk(child)

    for index, mesh in walk(root):
        if mesh not in programs or not 0 < root-mesh <= 65535:
            raise Unsupported
        vertex, runs, program = programs[mesh]
        kind, _, offset, count = struct.unpack_from('<4H', data, vertex)
        if (kind not in (41, 0x8029) or offset + count > MAX_POINTS or
                not 0 < len(runs) < 256):
            raise Unsupported
        points = data[vertex+8:mesh-4]
        joint = Joint(root - mesh, program, offset, count, bounds(points),
                      BATCH | (HEAD if index == HEAD_NODE else 0),
                      points, first=count)
        joints.append(joint)
        for i in range(count):
            owners[offset+i] = joint
        color = None
        for run in runs:
            start = vertex - 2*run.back
            header = start + 2*run.prefix
            mode = data[header] - 64
            unlit = data[header+1] & 1
            if start != header and data[start] != 8:
                # The cel shader consumes only diffuse and blend. A change
                # to ambient or specular keeps the preceding diffuse.
                if not 17 <= data[start] <= 23:
                    joint.flags &= ~BATCH
                elif data[start] & 1:
                    color = data[start:start+2] + data[start+4:start+8]
                elif color:
                    color = data[start:start+2] + color[2:]
            if not color:
                joint.flags &= ~BATCH
            paint = paints.setdefault((color, unlit), len(paints))
            if paint >= MAX_PAINTS or not 0 < run.strips <= 255:
                raise Unsupported
            at = header + 6
            stride = 6 if mode else 2
            for _ in range(run.strips):
                size = abs(struct.unpack_from('<h', data, at)[0])
                at += 2
                for pos in range(at, at + size*stride, stride):
                    slot = struct.unpack_from('<H', data, pos)[0]
                    if slot not in owners:
                        raise Unsupported
                    writer = owners[slot]
                    joint.flags |= writer.flags & HEAD
                    if not unlit:
                        local = slot - writer.offset
                        writer.first = min(writer.first, local)
                        writer.end = max(writer.end, local+1)
                at += size*stride
            joint.runs.append((run.strips, paint | (UNLIT if unlit else 0)))
    if len(visited) != NODE_COUNT or not joints or not any(j.flags & HEAD for j in joints):
        raise Unsupported
    for joint in joints:
        pair.outline(joint)
        joint.points = b''
    pair.bodies.append(joints)


def compile_pair(data, programs):
    if len(data) < 12 or data[:4] != b'PLAY':
        return None
    players = struct.unpack_from('<I', data, 8)[0]
    if players & 3 or players + 40 > len(data):
        return None
    # PlayerAssets.models[0][0] and [2][0]. Other variants use the same
    # general model programs, without the primary player's slot workspace.
    skating, graffiti = struct.unpack_from('<4xI28xI', data, players)
    if not 0 < skating < graffiti < len(data):
        return None
    data = bytes(data)
    pair = Pair(graffiti - skating)
    try:
        for root in (skating, graffiti):
            bake_body(data, root, programs, pair)
    except Unsupported:
        return None
    pair.outlines.clear()
    return pair


def emit(pairs):
    if not pairs:
        return '#define SKATER_PAIRS 0U\n'
    desc, joints, runs = [], [], []
    nj = nb = 0
    for pair in pairs:
        desc.append((pair.distance, len(joints), *(len(body) for body in pair.bodies)))
        for body in pair.bodies:
            nj = max(nj, len(body))
            nb = max(nb, sum(len(j.runs) for j in body))
            for j in body:
                joints.append((j.back, j.program, j.offset, j.count, j.first, j.end,
                               j.outline, len(runs), '{' + ', '.join(map(str, j.box)) + '}',
                               len(j.runs), j.flags))
                runs.extend(j.runs)
    if len(joints) > 65535 or len(runs) > 65535:
        raise ValueError('Skater plans exceed 16-bit addressing')
    out = [f'#define SKATER_PAIRS {len(desc)}U', f'#define BODY_NODES {NODE_COUNT}U',
           f'#define BODY_JOINTS {nj}U', f'#define BODY_BATCHES {nb}U',
           f'#define BODY_OUTLINE {max(1, max(p.positions for p in pairs))}U']
    for kind, name, rows in (('SkaterPair', 'skater_pairs', desc),
                            ('SkaterJoint', 'skater_joints', joints),
                            ('SkaterRun', 'skater_runs', runs)):
        out.append(f'_Alignas(32) static const {kind} {name}[] = {{')
        out.extend('    {' + ', '.join(map(str, row)) + '},' for row in rows)
        out.append('};')
    return '\n'.join(out) + '\n'
