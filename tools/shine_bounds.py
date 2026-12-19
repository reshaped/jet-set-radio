"""Animation envelopes for the compiled crowd walk.

Enumerate the game's two sampling phases, including the wrap back to key zero.
The emitter only uses this representation for certified dense tracks and the
matching walk. This keeps branch order, position overrides and scale identical
to the SH-4 path without storing the individual poses.
"""
from __future__ import annotations

from functools import lru_cache
import math
import struct


@lru_cache(maxsize=16384)
def rotation(x, y, z):
    """njRotateXYZ with a column vector and 16-bit turns."""
    unit = math.tau / 65536
    sx, cx = math.sin(x * unit), math.cos(x * unit)
    sy, cy = math.sin(y * unit), math.cos(y * unit)
    sz, cz = math.sin(z * unit), math.cos(z * unit)
    return (cz*cy, cz*sy*sx - sz*cx, cz*sy*cx + sz*sx,
            sz*cy, sz*sy*sx + cz*cx, sz*sy*cx - cz*sx,
            -sy, cy*sx, cy*cx)


def half_turn(a, b):
    # The subtraction wraps to short before C integer division towards zero.
    return a + int((((b - a + 32768) & 65535) - 32768) / 2)


def phases(data, base, clip):
    address, count, frames = clip
    rows = []
    for joint in range(count):
        track = address - base - 16 * (count - joint)
        pos, rot = struct.unpack_from('<II', data, track + 4)
        points = [struct.unpack_from('<3f', data, pos - base + 12*i) if pos else None
                  for i in range(frames)]
        angles = [struct.unpack_from('<3h', data, rot - base + 6*i) for i in range(frames)]
        samples = []
        for i, key in enumerate(angles):
            samples.append((points[i], rotation(*key)))
            xyz = (tuple((a + b) * 0.5 for a, b in zip(points[i-1], points[i]))
                   if pos else None)
            half = tuple(half_turn(a, b) for a, b in zip(angles[i-1], key))
            samples.append((xyz, rotation(*half)))
        rows.append(samples)
    return rows


def hierarchy(data, base, body):
    parent = -1
    saved = {}
    result = []
    for (source, count), flags in zip(body.joints, body.walk):
        start = source - base
        node = start + 12 + 24 * count + 24  # vertex list then Mesh
        pos = struct.unpack_from('<3f', data, node + 8) if flags & 16 else (0, 0, 0)
        scale = struct.unpack_from('<3f', data, node + 32) if flags & 8 else (1, 1, 1)
        points = [struct.unpack_from('<3f', data, start + 8 + 24*i) for i in range(count)]
        slot = flags & 3
        if slot:
            if flags & 4:
                parent = saved[slot]
            else:
                saved[slot] = parent
        result.append((parent, pos, scale, points))
        parent = len(result) - 1
    return result


def compose(parent, position, rotate, scale):
    """Three affine rows of parent * translation * rotation * scale."""
    x, y, z = position
    u, v, w = scale
    a, b, c, d, e, f, g, h, i, j, k, l = parent
    aa, ab, ac, ba, bb, bc, ca, cb, cc = rotate
    return ((a*aa + b*ba + c*ca)*u, (a*ab + b*bb + c*cb)*v,
            (a*ac + b*bc + c*cc)*w, a*x + b*y + c*z + d,
            (e*aa + f*ba + g*ca)*u, (e*ab + f*bb + g*cb)*v,
            (e*ac + f*bc + g*cc)*w, e*x + f*y + g*z + h,
            (i*aa + j*ba + k*ca)*u, (i*ab + j*bb + k*cb)*v,
            (i*ac + j*bc + k*cc)*w, i*x + j*y + k*z + l)


def envelope(joints, keys):
    """Distances from the root to the sides, bottom, top and ends."""
    if not joints or len(joints) != len(keys):
        raise ValueError('mismatched crowd rig and clip')
    dx = below = above = dz = 0
    identity = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0)
    mats = [None] * len(joints) + [identity]
    for sample in range(len(keys[0])):
        for index, (parent, pos, scale, points) in enumerate(joints):
            xyz, rotate = keys[index][sample]
            mat = compose(mats[parent], xyz or pos, rotate, scale)
            mats[index] = mat
            a, b, c, d, e, f, g, h, i, j, k, l = mat
            for x, y, z in points:
                px = abs(a*x + b*y + c*z + d)
                py = e*x + f*y + g*z + h
                pz = abs(i*x + j*y + k*z + l)
                if px > dx:
                    dx = px
                if py < -below:
                    below = -py
                if py > above:
                    above = py
                if pz > dz:
                    dz = pz
    return dx, below, above, dz


def pack(box):
    # Expand by a quarter unit before rounding outwards for the target's
    # FSCA and binary32 transforms. Never saturate a bound that cannot fit.
    scaled = tuple(math.ceil(x * 4) + 1 for x in box)
    if any(not 0 < x <= 255 for x in scaled):
        raise ValueError('crowd envelope out of range')
    return scaled


def group(envelopes):
    """Share a conservative union for rigs of similar reach, per animation."""
    members = {}
    sets = {}
    for key, boxes in envelopes.items():
        # Reach affects sharing only. Every individual box contributes to the
        # union even when different costumes have very different widths.
        family = (len(boxes), math.floor(max(box[2] for box in boxes) * 2))
        members[key] = family
        if family in sets:
            boxes = [tuple(map(max, a, b)) for a, b in zip(sets[family], boxes)]
        sets[family] = boxes
    packed = {key: tuple(map(pack, boxes)) for key, boxes in sets.items()}
    return {key: packed[family] for key, family in members.items()}
