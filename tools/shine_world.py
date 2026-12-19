"""Compile JGR placement rows into independently streamable Shine worlds."""
from __future__ import annotations

import argparse
from collections import defaultdict
from dataclasses import dataclass
import math
from pathlib import Path
import os
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import content
import scenery_cells

SHINE = Path(os.environ.get('SHINE', Path(__file__).resolve().parents[1] / 'external/shine'))
sys.path.insert(0, str(SHINE / 'tools'))
import shnw
from shnw import (MAX_POS, CORNER_EOL, WFLAG_TEXTURED, WFLAG_UV16,
                  WFLAG_DOUBLE_SIDED, WFLAG_FLAT, WFLAG_RECEIVE_SHADOW,
                  WFLAG_NO_FOG, WFLAG_PLAIN)

BASE = content.BUFFERS['stage_buffer']
LOAD_ADDRESS = content.LOAD_ADDRESS
SPLIT_CELLS = (52, 53, 55, 58)
PLACEMENT = struct.Struct('<i3f3i12x')
MODEL = struct.Struct('<II3f3i3fII')
MESH = struct.Struct('<II4f')

# Shibuya static sun light (src/stages/shibuya/stage.c:116)
SUN_DIR_RAW = (-1.0, -0.71, -1.0)
_sun_len = math.sqrt(sum(c * c for c in SUN_DIR_RAW))
SUN_DIR = tuple(c / _sun_len for c in SUN_DIR_RAW)
SUN_INTENSITY = 0.95
SUN_AMBIENT = 0.47
SHADOW_FACTOR = 128.0 / 256.0  # njSetCheapShadowMode(128)

WLIST_OPAQUE = 0
WLIST_PUNCH = 1
WLIST_TRANS = 2


# PowerVR2 CLX2 hardware bits
PCW_POLYGON = 0x80000000
PCW_GROUP = 0x00800000
PCW_STRIP_6 = 0x000C0000
PCW_LIST_OP = 0x00000000
PCW_LIST_TR = 0x02000000
PCW_LIST_PT = 0x04000000
PCW_SHADOW = 0x00000080
PCW_TEXTURE = 0x00000008
PCW_GOURAUD = 0x00000002
PCW_UV16 = 0x00000001

ISP_GEQUAL = 6 << 29
ISP_CULL_SMALL = 1 << 27
ISP_GOURAUD = 1 << 23
ISP_UV16 = 1 << 22

TSP_OPAQUE = (1 << 29) | (0 << 26) | 0x00080000
TSP_SRC_OVER = (4 << 29) | (5 << 26)
TSP_ALPHA = 0x00100000
TSP_NOFOG = 2 << 22
TSP_MODULATE_ALPHA = 3 << 6
TSP_FACTORS = 0xFC000000

# Ninja chunk flags (high byte of strip header)
FLAG_IGNORE_LIGHT = 0x01
FLAG_IGNORE_SPECULAR = 0x02
FLAG_IGNORE_AMBIENT = 0x04
FLAG_USE_ALPHA = 0x08
FLAG_DOUBLE_SIDED = 0x10
FLAG_FLAT_SHADE = 0x20
FLAG_ENV_MAP = 0x40

# Model node eval flags
MODEL_UNIT_POS = 0x01
MODEL_UNIT_ROT = 0x02
MODEL_UNIT_SCL = 0x04
MODEL_HIDE = 0x08
MODEL_SKIP_CHILDREN = 0x10
MODEL_ZXY = 0x20


def mat_identity():
    return (
        (1.0, 0.0, 0.0, 0.0),
        (0.0, 1.0, 0.0, 0.0),
        (0.0, 0.0, 1.0, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    )


def mat_mul(a, b):
    return tuple(
        tuple(
            a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c] + a[r][3] * b[3][c]
            for c in range(4)
        )
        for r in range(4)
    )


def mat_translate(x, y, z):
    return (
        (1.0, 0.0, 0.0, x),
        (0.0, 1.0, 0.0, y),
        (0.0, 0.0, 1.0, z),
        (0.0, 0.0, 0.0, 1.0),
    )


def mat_scale(x, y, z):
    return (
        (x, 0.0, 0.0, 0.0),
        (0.0, y, 0.0, 0.0),
        (0.0, 0.0, z, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    )


def _ang(a):
    return (a & 0xFFFF) * (2.0 * math.pi / 65536.0)


def mat_rx(a):
    if (a & 0xFFFF) == 0:
        return mat_identity()
    t = _ang(a)
    c, s = math.cos(t), math.sin(t)
    return (
        (1.0, 0.0, 0.0, 0.0),
        (0.0, c, -s, 0.0),
        (0.0, s, c, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    )


def mat_ry(a):
    if (a & 0xFFFF) == 0:
        return mat_identity()
    t = _ang(a)
    c, s = math.cos(t), math.sin(t)
    return (
        (c, 0.0, s, 0.0),
        (0.0, 1.0, 0.0, 0.0),
        (-s, 0.0, c, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    )


def mat_rz(a):
    if (a & 0xFFFF) == 0:
        return mat_identity()
    t = _ang(a)
    c, s = math.cos(t), math.sin(t)
    return (
        (c, -s, 0.0, 0.0),
        (s, c, 0.0, 0.0),
        (0.0, 0.0, 1.0, 0.0),
        (0.0, 0.0, 0.0, 1.0),
    )


def mat_rot_xyz(ax, ay, az):
    m = mat_identity()
    if az & 0xFFFF:
        m = mat_mul(m, mat_rz(az))
    if ay & 0xFFFF:
        m = mat_mul(m, mat_ry(ay))
    if ax & 0xFFFF:
        m = mat_mul(m, mat_rx(ax))
    return m


def mat_rot_zxy(ax, ay, az):
    m = mat_identity()
    if ay & 0xFFFF:
        m = mat_mul(m, mat_ry(ay))
    if ax & 0xFFFF:
        m = mat_mul(m, mat_rx(ax))
    if az & 0xFFFF:
        m = mat_mul(m, mat_rz(az))
    return m


def xform_point(m, p):
    x, y, z = p
    return (
        m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3],
        m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3],
        m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3],
    )


def mat_det3(m) -> float:
    return (
        m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
        - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
        + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0])
    )


def xform_normal(m, n):
    x, y, z = n
    nx = m[0][0] * x + m[0][1] * y + m[0][2] * z
    ny = m[1][0] * x + m[1][1] * y + m[1][2] * z
    nz = m[2][0] * x + m[2][1] * y + m[2][2] * z
    ln = math.sqrt(nx * nx + ny * ny + nz * nz)
    if ln > 1e-8:
        return (nx / ln, ny / ln, nz / ln)
    return (0.0, 1.0, 0.0)


def uv16_half(v: float) -> int:
    b = struct.unpack('<I', struct.pack('<f', v))[0]
    if (b & 0x7F800000) == 0x7F800000:
        return (b >> 16) & 0xFFFF
    rounded = b + 0x7FFF + ((b >> 16) & 1)
    return (rounded >> 16) & 0xFFFF


def uv16_pack(u: float, v: float) -> int:
    return (uv16_half(u) << 16) | uv16_half(v)


def uv16_close(u: float, v: float) -> bool:
    # The texture slot can change on reload. Qualify against the largest
    # legal dimension, with at most a quarter texel of absolute error.
    packed = uv16_pack(u, v)
    ru = struct.unpack('<f', struct.pack('<I', packed & 0xffff0000))[0]
    rv = struct.unpack('<f', struct.pack('<I', (packed << 16) & 0xffffffff))[0]
    return max(abs(ru - u), abs(rv - v)) * 1024 <= 0.25


def rgb565_exact(argb):
    # Compact corners cannot represent alpha. Check the RGB values after
    # the same bit replication as the SHNW packet writer.
    if argb >> 24 != 255:
        return False
    r, g, b = (argb >> 16) & 255, (argb >> 8) & 255, argb & 255
    return (r & 7) == (r >> 5) and (g & 3) == (g >> 6) and (b & 7) == (b >> 5)


def extract_afs_entry0(afs_bytes: bytes) -> bytes:
    magic, nfiles = struct.unpack_from('<4sI', afs_bytes, 0)
    if magic != b'AFS\x00' or nfiles < 1:
        raise ValueError('invalid AFS archive')
    off, sz = struct.unpack_from('<II', afs_bytes, 8)
    return afs_bytes[off:off + sz]


def load_table(image: bytes, entries: dict, name: str):
    e = entries[name]
    return struct.unpack_from(f'<{e.count}I', image, e.address - LOAD_ADDRESS)


def parse_vlist(data: bytes, addr: int, verts: dict):
    off = addr - BASE
    while True:
        head = struct.unpack_from('<H', data, off)[0]
        vtype = head & 0xFF
        if vtype == 255:
            break
        size_dwords = struct.unpack_from('<H', data, off + 2)[0]
        index_off, count = struct.unpack_from('<HH', data, off + 4)
        cur = off + 8
        if vtype == 34:  # NJD_CV
            for i in range(count):
                x, y, z = struct.unpack_from('<3f', data, cur)
                verts[index_off + i] = ((x, y, z), None, None)
                cur += 12
        elif vtype == 35:  # NJD_CV_D8 (unlit packed BGRA)
            for i in range(count):
                x, y, z, b, g, r, a = struct.unpack_from('<3f4B', data, cur)
                verts[index_off + i] = ((x, y, z), None, (r / 255.0, g / 255.0, b / 255.0, a / 255.0))
                cur += 16
        elif vtype == 41:  # NJD_CV_VN
            for i in range(count):
                x, y, z, nx, ny, nz = struct.unpack_from('<6f', data, cur)
                verts[index_off + i] = ((x, y, z), (nx, ny, nz), None)
                cur += 24
        elif vtype == 42:  # NJD_CV_VN_D8 (Easy draw passes D8 unlit!)
            for i in range(count):
                x, y, z, nx, ny, nz, b, g, r, a = struct.unpack_from('<6f4B', data, cur)
                verts[index_off + i] = ((x, y, z), (nx, ny, nz), (r / 255.0, g / 255.0, b / 255.0, a / 255.0))
                cur += 28
        else:
            raise ValueError(f'unexpected vertex chunk type {vtype}')
        if cur != off + 4 + size_dwords * 4:
            raise ValueError(f'invalid vertex chunk length at {off:#x}')
        off = cur


@dataclass
class ShadowVolume:
    low: tuple[float, float, float]
    high: tuple[float, float, float]
    planes: list[tuple[float, float, float, float]]
    # Per-face bounds, plane, and triangle vertices for non-convex volume splitting.
    faces: list[tuple]
    tris: list[tuple]
    is_convex: bool


def extract_shadow_volumes(image: bytes, data: bytes, entries: dict,
                           cells_name: str, models_name: str) -> list[ShadowVolume]:
    if not cells_name or cells_name not in entries or models_name not in entries:
        return []
    cells = load_table(image, entries, cells_name)
    models = load_table(image, entries, models_name)
    seen = {}
    for addr in cells:
        if not addr:
            continue
        pos = addr - BASE
        while True:
            idx, x, y, z, rx, ry, rz = PLACEMENT.unpack_from(data, pos)
            if idx < -1:
                break
            if idx >= 0 and idx < len(models) and models[idx]:
                seen[pos] = (idx, x, y, z, rx, ry, rz)
            pos += PLACEMENT.size

    volumes = []
    convex_count = 0

    for _off, (mid, x, y, z, rx, ry, rz) in seen.items():
        m_place = mat_mul(mat_translate(x, y, z), mat_rot_xyz(rx, ry, rz))
        wtris = []

        def walk(maddr, parent_m):
            while maddr:
                flags, mesh_p, px, py, pz, rrx, rry, rrz, sx, sy, sz, child_p, sib_p = MODEL.unpack_from(data, maddr - BASE)
                m = parent_m
                if not (flags & MODEL_UNIT_POS):
                    m = mat_mul(m, mat_translate(px, py, pz))
                if not (flags & MODEL_UNIT_ROT):
                    rot = mat_rot_zxy(rrx, rry, rrz) if (flags & MODEL_ZXY) else mat_rot_xyz(rrx, rry, rrz)
                    m = mat_mul(m, rot)
                if not (flags & MODEL_UNIT_SCL):
                    m = mat_mul(m, mat_scale(sx, sy, sz))
                if mesh_p and not (flags & MODEL_HIDE):
                    vlist_p, plist_p, cx, cy, cz, _ = MESH.unpack_from(data, mesh_p - BASE)
                    vmap = {}
                    if vlist_p:
                        parse_vlist(data, vlist_p, vmap)
                    wmap = {k: xform_point(m, v[0]) for k, v in vmap.items()}
                    if plist_p:
                        po = plist_p - BASE
                        while True:
                            ph = struct.unpack_from('<H', data, po)[0]
                            pt = ph & 0xFF
                            if pt == 255:
                                break
                            if pt == 56:
                                psz, info = struct.unpack_from('<HH', data, po + 2)
                                ntri = info & 0x3FFF
                                uoff = (info >> 14) & 3
                                cur = po + 6
                                for _ in range(ntri):
                                    i0, i1, i2 = struct.unpack_from('<HHH', data, cur)
                                    cur += (3 + uoff) * 2
                                    if i0 in wmap and i1 in wmap and i2 in wmap:
                                        wtris.append((wmap[i0], wmap[i1], wmap[i2]))
                                po += 4 + psz * 2
                            elif pt < 8:
                                po += 2
                            elif pt < 16:
                                po += 4
                            else:
                                psz = struct.unpack_from('<H', data, po + 2)[0]
                                po += 4 + psz * 2
                if child_p and not (flags & MODEL_SKIP_CHILDREN):
                    walk(child_p, m)
                maddr = sib_p

        walk(models[mid], m_place)
        if not wtris:
            continue

        # Split mesh into connected components so multi-building shadow models
        # yield individual convex hulls and tight AABBs!
        adj = defaultdict(list)

        def qpt(p):
            return (round(p[0], 2), round(p[1], 2), round(p[2], 2))

        for ti, (a, b, c) in enumerate(wtris):
            for p in (qpt(a), qpt(b), qpt(c)):
                adj[p].append(ti)

        visited = [False] * len(wtris)
        for ti in range(len(wtris)):
            if visited[ti]:
                continue
            comp = []
            stack = [ti]
            visited[ti] = True
            while stack:
                cur = stack.pop()
                comp.append(wtris[cur])
                for p in wtris[cur]:
                    for nxt in adj[qpt(p)]:
                        if not visited[nxt]:
                            visited[nxt] = True
                            stack.append(nxt)

            pts = [p for tri in comp for p in tri]
            xs = [p[0] for p in pts]
            ys = [p[1] for p in pts]
            zs = [p[2] for p in pts]
            low = (min(xs), min(ys), min(zs))
            high = (max(xs), max(ys), max(zs))
            cx, cy, cz = 0.5 * (low[0] + high[0]), 0.5 * (low[1] + high[1]), 0.5 * (low[2] + high[2])

            vol6 = 0.0
            for a, b, c in comp:
                ax, ay, az = a[0] - cx, a[1] - cy, a[2] - cz
                bx, by, bz = b[0] - cx, b[1] - cy, b[2] - cz
                cxp, cyp, czp = c[0] - cx, c[1] - cy, c[2] - cz
                vol6 += ax * (by * czp - bz * cyp) + ay * (bz * cxp - bx * czp) + az * (bx * cyp - by * cxp)
            sign = 1.0 if vol6 >= 0.0 else -1.0

            planes = []
            faces = []
            for a, b, c in comp:
                ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
                vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
                nx = (uy * vz - uz * vy) * sign
                ny = (uz * vx - ux * vz) * sign
                nz = (ux * vy - uy * vx) * sign
                ln = math.sqrt(nx * nx + ny * ny + nz * nz)
                if ln < 1e-6:
                    continue
                nx, ny, nz = nx / ln, ny / ln, nz / ln
                d = -(nx * a[0] + ny * a[1] + nz * a[2])
                fl = (min(a[0], b[0], c[0]), min(a[1], b[1], c[1]), min(a[2], b[2], c[2]))
                fh = (max(a[0], b[0], c[0]), max(a[1], b[1], c[1]), max(a[2], b[2], c[2]))
                faces.append((fl, fh, (nx, ny, nz, d), a, b, c))
                if not any(pnx * nx + pny * ny + pnz * nz > 0.9995 and abs(pd - d) < 0.05
                           for pnx, pny, pnz, pd in planes):
                    planes.append((nx, ny, nz, d))

            is_convex = len(planes) >= 4
            if is_convex:
                for nx, ny, nz, d in planes:
                    for vx, vy, vz in pts:
                        if nx * vx + ny * vy + nz * vz + d > 0.25:
                            is_convex = False
                            break
                    if not is_convex:
                        break
            if is_convex:
                convex_count += 1
            volumes.append(ShadowVolume(low, high, planes, faces, comp, is_convex))

    print(f'Shadow components: {len(volumes)} total ({convex_count} convex, {len(volumes) - convex_count} non-convex)')
    return volumes


def point_in_mesh(pt, vol: ShadowVolume) -> bool:
    px, py, pz = pt
    if (px < vol.low[0] or px > vol.high[0] or
            py < vol.low[1] or py > vol.high[1] or
            pz < vol.low[2] or pz > vol.high[2]):
        return False
    if vol.is_convex:
        for nx, ny, nz, d in vol.planes:
            if nx * px + ny * py + nz * pz + d > 1e-4:
                return False
        return True
    dx, dy, dz = 1.0, 0.00137, 0.00293
    hits = 0
    for a, b, c in vol.tris:
        e1x, e1y, e1z = b[0] - a[0], b[1] - a[1], b[2] - a[2]
        e2x, e2y, e2z = c[0] - a[0], c[1] - a[1], c[2] - a[2]
        hx = dy * e2z - dz * e2y
        hy = dz * e2x - dx * e2z
        hz = dx * e2y - dy * e2x
        det = e1x * hx + e1y * hy + e1z * hz
        if abs(det) < 1e-8:
            continue
        inv_det = 1.0 / det
        sx, sy, sz = px - a[0], py - a[1], pz - a[2]
        u = (sx * hx + sy * hy + sz * hz) * inv_det
        if u < 0.0 or u > 1.0:
            continue
        qx = sy * e1z - sz * e1y
        qy = sz * e1x - sx * e1z
        qz = sx * e1y - sy * e1x
        v = (dx * qx + dy * qy + dz * qz) * inv_det
        if v < 0.0 or u + v > 1.0:
            continue
        t = (e2x * qx + e2y * qy + e2z * qz) * inv_det
        if t > 1e-5:
            hits += 1
    return (hits & 1) == 1


def _lerp_vert(a, b, t):
    return (
        a[0] + (b[0] - a[0]) * t,
        a[1] + (b[1] - a[1]) * t,
        a[2] + (b[2] - a[2]) * t,
        a[3] + (b[3] - a[3]) * t,
        a[4] + (b[4] - a[4]) * t,
        a[5] + (b[5] - a[5]) * t,
        a[6] + (b[6] - a[6]) * t,
        a[7] + (b[7] - a[7]) * t,
        a[8] + (b[8] - a[8]) * t,
    )


def _split_poly_plane(poly, plane):
    nx, ny, nz, d = plane
    eps = 1e-4
    dists = [nx * v[0] + ny * v[1] + nz * v[2] + d for v in poly]
    if all(dist <= eps for dist in dists):
        return poly, None
    if all(dist >= -eps for dist in dists):
        return None, poly

    ins = []
    outs = []
    n = len(poly)
    for i in range(n):
        va = poly[i]
        vb = poly[(i + 1) % n]
        da = dists[i]
        db = dists[(i + 1) % n]
        a_in = da <= 0.0
        b_in = db <= 0.0
        if a_in:
            ins.append(va)
        else:
            outs.append(va)
        if a_in != b_in:
            denom = da - db
            t = da / denom if abs(denom) > 1e-12 else 0.5
            t = max(0.0, min(1.0, t))
            mid = _lerp_vert(va, vb, t)
            ins.append(mid)
            outs.append(mid)
    return (ins if len(ins) >= 3 else None), (outs if len(outs) >= 3 else None)


def _triangulate_poly(poly):
    tris = []
    v0 = poly[0]
    for i in range(1, len(poly) - 1):
        tris.append((v0, poly[i], poly[i + 1]))
    return tris


def _poly_area2(tri):
    a, b, c = tri
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    cx = uy * vz - uz * vy
    cy = uz * vx - ux * vz
    cz = ux * vy - uy * vx
    return cx * cx + cy * cy + cz * cz


def _poly_aabb(poly):
    xs = [v[0] for v in poly]
    ys = [v[1] for v in poly]
    zs = [v[2] for v in poly]
    return (min(xs), min(ys), min(zs)), (max(xs), max(ys), max(zs))


def _seg_hits_tri_3d(p0, p1, a, b, c):
    """True if segment p0->p1 lies close to / overlaps triangle (a,b,c) in its plane."""
    # Project both segment endpoints and triangle onto the dominant 2D plane of (a,b,c)
    ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
    vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
    nx = abs(uy * vz - uz * vy)
    ny = abs(uz * vx - ux * vz)
    nz = abs(ux * vy - uy * vx)
    if nx >= ny and nx >= nz:
        i0, i1 = 1, 2
    elif ny >= nz:
        i0, i1 = 0, 2
    else:
        i0, i1 = 0, 1

    # Quick 2D AABB overlap first
    s_l0, s_h0 = (p0[i0], p1[i0]) if p0[i0] < p1[i0] else (p1[i0], p0[i0])
    s_l1, s_h1 = (p0[i1], p1[i1]) if p0[i1] < p1[i1] else (p1[i1], p0[i1])
    t_l0 = min(a[i0], b[i0], c[i0])
    t_h0 = max(a[i0], b[i0], c[i0])
    t_l1 = min(a[i1], b[i1], c[i1])
    t_h1 = max(a[i1], b[i1], c[i1])
    if s_h0 < t_l0 - 0.05 or s_l0 > t_h0 + 0.05 or s_h1 < t_l1 - 0.05 or s_l1 > t_h1 + 0.05:
        return False

    # Test midpoint + endpoints + 2D segment-edge crossings against triangle (a,b,c)
    ax, ay = a[i0], a[i1]
    bx, by = b[i0], b[i1]
    cx, cy = c[i0], c[i1]

    def pt_in_tri(px, py):
        d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by)
        d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy)
        d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay)
        has_neg = (d1 < -1e-4) or (d2 < -1e-4) or (d3 < -1e-4)
        has_pos = (d1 > 1e-4) or (d2 > 1e-4) or (d3 > 1e-4)
        return not (has_neg and has_pos)

    start, end = (p0[i0], p0[i1]), (p1[i0], p1[i1])
    if pt_in_tri(*start) or pt_in_tri(*end):
        return True

    def side(a, b, p):
        return (b[0]-a[0])*(p[1]-a[1]) - (b[1]-a[1])*(p[0]-a[0])

    vertices = [(ax, ay), (bx, by), (cx, cy)]
    for i, q in enumerate(vertices):
        r = vertices[i-1]
        if any(max(start[k],end[k]) < min(q[k],r[k]) or
               min(start[k],end[k]) > max(q[k],r[k]) for k in range(2)):
            continue
        if (side(q,r,start)*side(q,r,end) <= 0 and
                side(start,end,q)*side(start,end,r) <= 0):
            return True
    return False


def _poly_plane_cross_seg(poly, plane):
    """Return the (p0, p1) crossing segment where convex polygon crosses plane, or None."""
    nx, ny, nz, d = plane
    dists = [nx * v[0] + ny * v[1] + nz * v[2] + d for v in poly]
    if min(dists) >= -0.02 or max(dists) <= 0.02:
        return None
    pts = []
    n = len(poly)
    for i in range(n):
        da, db = dists[i], dists[(i + 1) % n]
        if (da <= 0.0) != (db <= 0.0):
            denom = da - db
            t = da / denom if abs(denom) > 1e-12 else 0.5
            va, vb = poly[i], poly[(i + 1) % n]
            pts.append((va[0] + (vb[0] - va[0]) * t,
                        va[1] + (vb[1] - va[1]) * t,
                        va[2] + (vb[2] - va[2]) * t))
            if len(pts) == 2:
                return pts[0], pts[1]
    return None


def apply_shadows_to_triangle(tri, volumes: list[ShadowVolume], stats: dict):
    """Clip large triangles along up to 2 intersecting shadow faces; classify smaller ones by centroid."""
    a, b, c = tri
    t_lx = min(a[0], b[0], c[0])
    t_hx = max(a[0], b[0], c[0])
    t_ly = min(a[1], b[1], c[1])
    t_hy = max(a[1], b[1], c[1])
    t_lz = min(a[2], b[2], c[2])
    t_hz = max(a[2], b[2], c[2])

    hits = []
    for vol in volumes:
        if (t_hx < vol.low[0] or t_lx > vol.high[0] or
                t_hy < vol.low[1] or t_ly > vol.high[1] or
                t_hz < vol.low[2] or t_lz > vol.high[2]):
            continue
        hits.append(vol)
    if not hits:
        return [(tri, False)]

    min_edge = stats.get('min_edge', 200.0)
    max_cuts = stats.get('max_cuts', 2)
    e2 = max(
        (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 + (a[2] - b[2]) ** 2,
        (b[0] - c[0]) ** 2 + (b[1] - c[1]) ** 2 + (b[2] - c[2]) ** 2,
        (c[0] - a[0]) ** 2 + (c[1] - a[1]) ** 2 + (c[2] - a[2]) ** 2,
    )
    if max_cuts <= 0 or e2 < min_edge * min_edge:
        inv = 1.0 / 3.0
        cent = ((a[0] + b[0] + c[0]) * inv, (a[1] + b[1] + c[1]) * inv, (a[2] + b[2] + c[2]) * inv)
        sh = any(point_in_mesh(cent, v) for v in hits)
        if sh:
            stats['shadowed_tris'] = stats.get('shadowed_tris', 0) + 1
        return [(tri, sh)]

    cut_faces = []
    for vol in hits:
        for fl, fh, fplane, fa, fb, fc in vol.faces:
            if (t_hx < fl[0] or t_lx > fh[0] or
                    t_hy < fl[1] or t_ly > fh[1] or
                    t_hz < fl[2] or t_lz > fh[2]):
                continue
            seg = _poly_plane_cross_seg(tri, fplane)
            if seg is None or not _seg_hits_tri_3d(seg[0], seg[1], fa, fb, fc):
                continue
            nx, ny, nz, d = fplane
            if not any(abs(nx * p[0][0] + ny * p[0][1] + nz * p[0][2]) > 0.995 and abs(d - p[0][3]) < 0.2
                       for p in cut_faces):
                cut_faces.append((fplane, fa, fb, fc))
                if len(cut_faces) >= max_cuts:
                    break
        if len(cut_faces) >= max_cuts:
            break

    if not cut_faces:
        inv = 1.0 / 3.0
        cent = ((a[0] + b[0] + c[0]) * inv, (a[1] + b[1] + c[1]) * inv, (a[2] + b[2] + c[2]) * inv)
        sh = any(point_in_mesh(cent, v) for v in hits)
        if sh:
            stats['shadowed_tris'] = stats.get('shadowed_tris', 0) + 1
        return [(tri, sh)]

    frags = [[a, b, c]]
    for fplane, fa, fb, fc in cut_faces:
        new_frags = []
        for fg in frags:
            seg = _poly_plane_cross_seg(fg, fplane)
            if seg is not None and _seg_hits_tri_3d(seg[0], seg[1], fa, fb, fc):
                pin, pout = _split_poly_plane(fg, fplane)
                if pin is not None and pout is not None:
                    new_frags.append(pin)
                    new_frags.append(pout)
                    continue
            new_frags.append(fg)
        frags = new_frags

    in_f = []
    out_f = []
    for fg in frags:
        inv = 1.0 / len(fg)
        cent = (
            sum(v[0] for v in fg) * inv,
            sum(v[1] for v in fg) * inv,
            sum(v[2] for v in fg) * inv,
        )
        if any(point_in_mesh(cent, v) for v in hits):
            in_f.append(fg)
        else:
            out_f.append(fg)

    if not in_f:
        return [(tri, False)]
    if not out_f:
        stats['shadowed_tris'] = stats.get('shadowed_tris', 0) + 1
        return [(tri, True)]

    stats['splits'] = stats.get('splits', 0) + 1
    stats['shadowed_tris'] = stats.get('shadowed_tris', 0) + len(in_f)
    out = []
    for poly in out_f:
        for t in _triangulate_poly(poly):
            if _poly_area2(t) > 1e-4:
                out.append((t, False))
    for poly in in_f:
        for t in _triangulate_poly(poly):
            if _poly_area2(t) > 1e-4:
                out.append((t, True))
    return out


def pack_argb(r: float, g: float, b: float, a: float) -> int:
    ai = max(0, min(255, int(a * 255.0 + 0.5)))
    ri = max(0, min(255, int(r * 255.0 + 0.5)))
    gi = max(0, min(255, int(g * 255.0 + 0.5)))
    bi = max(0, min(255, int(b * 255.0 + 0.5)))
    return (ai << 24) | (ri << 16) | (gi << 8) | bi


def extract_meshes(data: bytes, model_addr: int, place_m, group: int,
                            model_id: int, force_punch: bool,
                            light=None):
    if light is None:
        lr, lg, lb = 1.0, 1.0, 1.0
        ldx, ldy, ldz = SUN_DIR
        linten, lamb = SUN_INTENSITY, SUN_AMBIENT
    else:
        lr, lg, lb, ldx, ldy, ldz, linten, lamb = light
    meshes = []
    visited = set()

    def walk(maddr, parent_m):
        while maddr:
            if maddr in visited or not 0 <= maddr - BASE <= len(data) - MODEL.size:
                raise ValueError(f'cyclic or invalid model at {maddr:#x}')
            visited.add(maddr)
            flags, mesh_p, px, py, pz, rx, ry, rz, sx, sy, sz, child_p, sib_p = MODEL.unpack_from(data, maddr - BASE)
            m = parent_m
            if not (flags & MODEL_UNIT_POS):
                m = mat_mul(m, mat_translate(px, py, pz))
            if not (flags & MODEL_UNIT_ROT):
                rot = mat_rot_zxy(rx, ry, rz) if (flags & MODEL_ZXY) else mat_rot_xyz(rx, ry, rz)
                m = mat_mul(m, rot)
            if not (flags & MODEL_UNIT_SCL):
                m = mat_mul(m, mat_scale(sx, sy, sz))

            if mesh_p and not (flags & MODEL_HIDE):
                vlist_p, plist_p, cx, cy, cz, _ = MESH.unpack_from(data, mesh_p - BASE)
                vmap = {}
                if vlist_p:
                    parse_vlist(data, vlist_p, vmap)
                mirrored = mat_det3(m) < 0.0
                lit_verts = {}
                for vid, (pos, norm, d8) in vmap.items():
                    wp = xform_point(m, pos)
                    if d8 is not None:
                        # NJD_CV_D8 / NJD_CV_VN_D8: Easy draw outputs packed ARGB unlit!
                        lit_verts[vid] = (wp, None, d8)
                    elif norm is not None:
                        wn = xform_normal(m, norm)
                        dot = wn[0] * ldx + wn[1] * ldy + wn[2] * ldz
                        inten = max(lamb, lamb - linten * dot)
                        if inten > 1.0:
                            inten = 1.0
                        lit_verts[vid] = (wp, (lr * inten, lg * inten, lb * inten), None)
                    else:
                        lit_verts[vid] = (wp, (lr, lg, lb), None)

                if plist_p:
                    buckets = []
                    _parse_plist(data, plist_p, lit_verts, group, model_id,
                                 force_punch, buckets, mirrored)
                    meshes.append((xform_point(m, (cx, cy, cz)), buckets))

            if child_p and not (flags & MODEL_SKIP_CHILDREN):
                walk(child_p, m)
            maddr = sib_p

    walk(model_addr, place_m)
    return meshes


def _parse_plist(data: bytes, plist_addr: int, lit_verts: dict,
                 group: int, model_id: int, force_punch: bool,
                 buckets: list, mirrored: bool = False):
    off = plist_addr - BASE
    blend_tsp = None
    tex_index = None
    tex_tsp = 0
    diffuse = None

    while True:
        head = struct.unpack_from('<H', data, off)[0]
        off += 2
        ptype = head & 0xFF
        if ptype == 255:
            break
        if ptype < 8:
            if ptype not in (0, 1):
                raise ValueError(f'unsupported state command {ptype} at {off-2:#x}')
            if ptype == 1:
                blend_tsp = ((head << 18) & TSP_FACTORS)
            continue
        if ptype < 16:
            if ptype != 8:
                raise ValueError(f'unsupported texture command {ptype} at {off-2:#x}')
            n = struct.unpack_from('<H', data, off)[0]
            off += 2
            tex_index = n & 0x1FFF
            clamp_flip = (head & ((0x00060000 | 0x00018000) >> 3)) << 3
            mipmap_d = head & 0x00000F00
            ss_bi = (n & (0x2000 | 0x4000)) >> 1
            tex_tsp = clamp_flip | mipmap_d | ss_bi
            continue
        if ptype < 64:
            if ptype not in range(16, 24):
                raise ValueError(f'unsupported material {ptype} at {off-2:#x}')
            blend_tsp = (head << 18) & TSP_FACTORS
            size_words = struct.unpack_from('<H', data, off)[0]
            off += 2
            if size_words != 2 * bin(ptype & 7).count('1') or off + 2 * size_words > len(data):
                raise ValueError(f'invalid material size at {off-4:#x}')
            if ptype & 1:
                b, g, r, a = struct.unpack_from('<4B', data, off)
                diffuse = (a / 255.0, r / 255.0, g / 255.0, b / 255.0)
            off += size_words * 2
            continue

        size_words = struct.unpack_from('<H', data, off)[0]
        off += 2
        end_off = off + size_words * 2
        if ptype not in (64, 65, 66) or not size_words or end_off > len(data):
            raise ValueError(f'unsupported or truncated strip {ptype} at {off-4:#x}')
        info = struct.unpack_from('<H', data, off)[0]
        off += 2
        nstrips = info & 0x3FFF
        uoff = (info >> 14) & 3
        sflags = (head >> 8) & 0xFF

        textured = ptype in (65, 66)
        uv_scale = (1.0 / 256.0) if ptype == 65 else (1.0 / 1024.0)
        use_alpha = bool(sflags & FLAG_USE_ALPHA)
        double_sided = bool(sflags & FLAG_DOUBLE_SIDED)
        flat = bool(sflags & FLAG_FLAT_SHADE)
        ignore_light = bool(sflags & FLAG_IGNORE_LIGHT)

        # This format does not carry live Ninja state across mesh boundaries.
        # Fail the bake if a new source asset actually requires it.
        if sflags & FLAG_ENV_MAP or (textured and tex_index is None) or (
                use_alpha and not force_punch and blend_tsp is None):
            raise ValueError(f'unsupported or inherited strip state at {off-6:#x}')
        if use_alpha:
            list_id = WLIST_PUNCH if force_punch else WLIST_TRANS
        else:
            list_id = WLIST_OPAQUE

        if list_id == WLIST_OPAQUE:
            mat_tsp = TSP_OPAQUE | TSP_NOFOG | TSP_MODULATE_ALPHA | (tex_tsp if textured else 0)
        elif list_id == WLIST_PUNCH:
            mat_tsp = TSP_SRC_OVER | TSP_ALPHA | TSP_NOFOG | TSP_MODULATE_ALPHA | (tex_tsp if textured else 0)
        else:
            mat_tsp = blend_tsp | TSP_ALPHA | TSP_NOFOG | TSP_MODULATE_ALPHA | (tex_tsp if textured else 0)

        if textured:
            cg, cmid, ctidx = group, model_id, tex_index
        else:
            cg, cmid, ctidx = 0xFFFF, 0xFFFF, 0xFFFF

        mat_key = (list_id, textured, cg, cmid, ctidx, mat_tsp, double_sided, flat)

        a, r, g, b = diffuse or (1, 1, 1, 1)
        if textured:
            br, bg, bb = 1.0, 1.0, 1.0
            ba = a if use_alpha else 1.0
        else:
            ba, br, bg, bb = a, r, g, b
            if not use_alpha:
                ba = 1.0

        for _ in range(nstrips):
            signed_len = struct.unpack_from('<h', data, off)[0]
            off += 2
            rev = signed_len < 0
            count = abs(signed_len)
            words = count * (3 if textured else 1) + max(0, count - 2) * uoff
            if count < 3 or off + 2 * words > end_off:
                raise ValueError(f'invalid strip length {count} at {off-2:#x}')
            corners = []
            for ci in range(count):
                if textured:
                    vi, ui, vvi = struct.unpack_from('<Hhh', data, off)
                    off += 6
                    u, v = ui * uv_scale, vvi * uv_scale
                else:
                    vi = struct.unpack_from('<H', data, off)[0]
                    off += 2
                    u, v = 0.0, 0.0
                if ci >= 2 and uoff:
                    off += uoff * 2
                if vi not in lit_verts:
                    raise ValueError(f'invalid vertex index {vi} at {off:#x}')
                wp, lit_rgb, d8 = lit_verts[vi]
                if d8 is None and diffuse is None and (not textured or use_alpha):
                    raise ValueError(f'inherited diffuse at {off:#x}')
                if d8 is not None:
                    # D8 color overrides lighting (exact njCnkEasyVertexVND8 / VD8)
                    cr, cg, cb, ca = d8
                elif ignore_light:
                    cr, cg, cb, ca = br, bg, bb, ba
                else:
                    cr, cg, cb, ca = br * lit_rgb[0], bg * lit_rgb[1], bb * lit_rgb[2], ba
                corners.append((wp[0], wp[1], wp[2], u, v, cr, cg, cb, ca))

            # Only consecutive equivalent runs can share a block. Preserve
            # authored A/B/A order for blended and equal-depth surfaces.
            if not buckets or buckets[-1][0] != mat_key:
                buckets.append((mat_key, []))
            buckets[-1][1].append((corners, rev ^ mirrored))

        off = end_off


# Easy uses KM_CULLSMALL. A strip winding does not certify a one-sided
# surface. The game leaves normal-cone rejection disabled even for meshes
# without FLAG_DOUBLE_SIDED.
def triangles(strip, reverse):
    for k, v in enumerate(strip[2:]):
        a, b = strip[k:k + 2]
        yield (b, a, v) if reverse ^ bool(k & 1) else (a, b, v)


def lit_strips(strips, volumes, stats):
    def color(v, shadow):
        f = SHADOW_FACTOR if shadow else 1.0
        return (*v[:5], pack_argb(v[5] * f, v[6] * f, v[7] * f, v[8]))

    for strip, reverse in strips:
        if not volumes:
            yield [color(v, False) for v in strip], reverse
            continue
        # Only break the strip at an actual cut or a change of shading.
        run = []
        for i, tri in enumerate(triangles(strip, reverse)):
            parts = list(apply_shadows_to_triangle(tri, volumes, stats))
            whole = len(parts) == 1 and tuple(parts[0][0]) == tri
            if run and (not whole or parts[0][1] != shade):
                yield run, winding
                run = []
            if not whole:
                for piece, dark in parts:
                    yield [color(v, dark) for v in piece], False
            elif run:
                run.append(color(strip[i + 2], shade))
            else:
                shade = parts[0][1]
                winding = reverse ^ bool(i & 1)
                run = [color(v, shade) for v in strip[i:i + 3]]
        if run:
            yield run, winding


def _has_tall_facade_quad(strip) -> bool:
    if len(strip) < 4:
        return False
    for i in range(len(strip) - 3):
        a, b, c, d = strip[i], strip[i + 1], strip[i + 2], strip[i + 3]
        if (abs(a[1] - d[1]) >= 200.0 and (abs(a[0] - d[0]) >= 120.0 or abs(a[2] - d[2]) >= 120.0) and
                abs(b[1] - c[1]) >= 200.0 and (abs(b[0] - c[0]) >= 120.0 or abs(b[2] - c[2]) >= 120.0)):
            return True
    return False


def coalesce_opaque_buckets(buckets):
    """Merge same-material WLIST_OPAQUE buckets unless an intervening opaque bucket overlaps in 3D AABB."""
    def strip_aabb(strips):
        xs = [v[0] for s, _ in strips for v in s]
        ys = [v[1] for s, _ in strips for v in s]
        zs = [v[2] for s, _ in strips for v in s]
        return (min(xs), min(ys), min(zs), max(xs), max(ys), max(zs))

    def overlaps(a, b):
        return not (a[3] < b[0] - 0.05 or a[0] > b[3] + 0.05 or
                    a[4] < b[1] - 0.05 or a[1] > b[4] + 0.05 or
                    a[5] < b[2] - 0.05 or a[2] > b[5] + 0.05)

    out = []
    for mkey, strips in buckets:
        if not strips:
            continue
        if mkey[0] != WLIST_OPAQUE:
            out.append([mkey, list(strips), None])
            continue
        box = strip_aabb(strips)
        merged = False
        for idx in range(len(out) - 1, -1, -1):
            pmk, pstrips, pbox = out[idx]
            if pmk[0] != WLIST_OPAQUE:
                continue
            if pmk == mkey:
                pstrips.extend(strips)
                out[idx][2] = (
                    min(pbox[0], box[0]), min(pbox[1], box[1]), min(pbox[2], box[2]),
                    max(pbox[3], box[3]), max(pbox[4], box[4]), max(pbox[5], box[5]),
                )
                merged = True
                break
            if overlaps(pbox, box):
                break
        if not merged:
            out.append([mkey, list(strips), box])
    return [(mk, st) for mk, st, _ in out]


def _ground_triangle(a, b, c):
    # Search substantial horizontal footprints for shadow receivers.
    # This scheduling hint never affects the submitted surface.
    return abs((b[0] - a[0]) * (c[2] - a[2]) -
               (b[2] - a[2]) * (c[0] - a[0])) >= 1024.0


def pack_blocks(strips, mkey, receive_shadow=True):
    lid, textured, _, _, _, _, double_sided, flat = mkey
    indices, corners = {}, []
    has_wall = has_ground = False

    def flush():
        low = tuple(map(min, zip(*indices)))
        high = tuple(map(max, zip(*indices)))
        short = not textured or all(uv16_close(c[2], c[3]) for c in corners)
        flags = (WFLAG_TEXTURED if textured else WFLAG_PLAIN) | WFLAG_NO_FOG
        if receive_shadow:
            flags |= WFLAG_RECEIVE_SHADOW
        if short:
            flags |= WFLAG_UV16
        if double_sided:
            flags |= WFLAG_DOUBLE_SIDED
        if flat:
            flags |= WFLAG_FLAT
        compact = short and all(rgb565_exact(c[4]) for c in corners)
        unique = len({c[4] for c in corners})
        indexed = short and unique + 1 < len(corners)
        # A solid block costs eight extra bytes with an exact ARGB palette. It saves an
        # RGB565 conversion at every corner.
        mode = 3 if indexed else 2 if compact else 1 if short else 0
        if not (lid == WLIST_OPAQUE and textured and not flat and has_wall):
            mode |= shnw.BLOCK_NO_WALL
        if lid != WLIST_OPAQUE or not has_ground:
            mode |= shnw.BLOCK_NO_GROUND
        mode |= shnw.BLOCK_EXTENTS
        if len(corners) == len(indices):
            mode |= shnw.BLOCK_LINEAR
        return dict(low=low, high=high, positions=list(indices), corners=corners,
                    list=lid, flags=flags, corner_mode=mode, axis=(0, 0, 0),
                    tan_sq=-1, r_over_cos=0)

    for strip, reverse in strips:
        # Overlap two vertices if a single strip exceeds the projection scratchpad.
        while len(strip) >= 3:
            part = strip[:MAX_POS]
            if len(indices.keys() | {v[:3] for v in part}) > MAX_POS or len(corners) + len(part) > 512:
                yield flush()
                indices, corners = {}, []
                has_wall = has_ground = False
            if _has_tall_facade_quad(part):
                has_wall = True
            for i, v in enumerate(part):
                idx = indices.setdefault(v[:3], len(indices))
                hints = CORNER_EOL if i + 1 == len(part) else 0
                if lid == WLIST_OPAQUE:
                    if i >= 2 and _ground_triangle(part[i-2], part[i-1], v):
                        has_ground = True
                    else:
                        hints |= shnw.CORNER_NO_GROUND
                corners.append((idx * 16, hints, *v[3:]))
            strip = strip[len(part) - 2:]
            reverse ^= bool(len(part) & 1)
    if corners:
        yield flush()


SCALED_PLACEMENT = struct.Struct('<i3f3i3f12x')

STAGE_SPECS = {
    1: {
        'name': 'shibuya',
        'afs': 'STAGE1.AFS',
        'cells': 63,
        'groups': [(0, 'list'), (2, 'list'), (3, 'row')],
        'no_depth_groups': {2},
        'shadow': ('stage1_group5_cells', 'stage1_group5_models'),
        'shadow_min_edge': 200.0,
        'shadow_max_cuts': 2,
        # Shibuya sets 0x4000 on punch-through props. Benten sets 0x4400
        # and keeps NJD_CONTROL_3D_SHADOW on its punch-through props.
        'punch_ids': {3: set(range(46, 53))},
        'punch_shadows': False,
        'const_light': (1.0, 1.0, 1.0, -1.0, -0.71, -1.0, 0.95, 0.47),
    },
    2: {
        'name': 'kogane',
        'afs': 'STAGE2.AFS',
        'cells': 114,
        'groups': [(0, 'scaled_row'), (1, 'row'), (2, 'scaled_row')],
        'no_depth_groups': {2},
        'shadow': ('stage2_group4_cells', 'stage2_group4_models'),
        'shadow_min_edge': 200.0,
        'shadow_max_cuts': 2,
        'punch_ids': {},
        'const_light': None,
    },
    3: {
        'name': 'benten',
        'afs': 'STAGE3.AFS',
        'cells': 46,
        'groups': [(0, 'row'), (1, 'row'), (2, 'scaled_row')],
        'no_depth_groups': {1},
        'shadow': None,
        'punch_ids': {1: {7, 8, 9, 30, 73}, 2: {83, 84}},
        'const_light': None,
    },
    5: {
        'name': 'bantam',
        'afs': 'STAGE5.AFS',
        'cells': 71,
        'groups': [(0, 'row'), (1, 'row'), (2, 'scaled_row')],
        'shadow': ('stage5_group3_cells', 'stage5_group4_models'),
        'shadow_min_edge': 580.0,
        'shadow_max_cuts': 1,
        'punch_ids': {},
        'const_light': None,
    },
    6: {
        'name': 'grind_square',
        'afs': 'STAGE6.AFS',
        'cells': 81,
        'groups': [(0, 'row'), (1, 'row'), (2, 'scaled_row')],
        'no_depth_groups': {1},
        'shadow': None,
        'punch_ids': {},
        'const_light': None,
    },
}


def _norm_light(raw):
    r, g, b, dx, dy, dz, inten, amb = raw
    ln = math.sqrt(dx * dx + dy * dy + dz * dz) or 1.0
    return (r, g, b, dx / ln, dy / ln, dz / ln, inten, amb)


def load_stage_lights(image: bytes, stage_num: int, cell_count: int):
    spec = STAGE_SPECS[stage_num]
    if spec['const_light'] is not None:
        cl = _norm_light(spec['const_light'])
        return [cl] * cell_count
    e = next(x for x in content.entries() if x.name == f'stage{stage_num}_lights')
    out = []
    for i in range(cell_count):
        v = struct.unpack_from('<8f', image, e.address - LOAD_ADDRESS + i * 32)
        out.append(_norm_light(v))
    return out


def _mesh_range(offset, group, counts):
    """Keep the game-specific placement directory in the SHNW cell tag.

    The live byte offset has two alignment bits and fits in 22 bits. Use
    the low bits for the group and the high ten bits for the two spans.
    """
    near, far = counts
    if (not 0 <= offset <= 0x2e0000 - 16 or offset & 3 or not 0 <= group < 4
            or not 0 <= near < 32 or not 0 <= far < 32 or not near + far):
        raise ValueError(f'invalid stage placement {offset:#x}/{group} with {near}+{far} meshes')
    return offset | group | (near << 27) | (far << 22)


def encode_bank(placements, models, data, spec, volumes, stats):
    """One SHNW cell per mesh. The tag identifies the live placement and group.
    A parallel array of world-space mesh centers preserves Ninja depth tests."""
    mat_map = {}
    mat_descs = []

    def get_mat_id(mkey, use_uv16: bool, receive_shadow: bool) -> int:
        full_key = (mkey, use_uv16, receive_shadow)
        if full_key in mat_map:
            return mat_map[full_key]
        list_id, textured, tex_group, tex_slot, tex_index, mat_tsp, double_sided, flat = mkey
        pcw = PCW_POLYGON | PCW_GROUP | PCW_STRIP_6
        if receive_shadow:
            pcw |= PCW_SHADOW
        if list_id == WLIST_PUNCH:
            pcw |= PCW_LIST_PT
        elif list_id == WLIST_TRANS:
            pcw |= PCW_LIST_TR
        if textured:
            pcw |= PCW_TEXTURE
        if not flat:
            pcw |= PCW_GOURAUD
        if textured and use_uv16:
            pcw |= PCW_UV16

        isp = ISP_GEQUAL | ISP_CULL_SMALL | (1 << 25 if textured else 0)
        if not flat:
            isp |= ISP_GOURAUD
        if textured and use_uv16:
            isp |= ISP_UV16

        flags = (WFLAG_TEXTURED if textured else WFLAG_PLAIN) | WFLAG_NO_FOG
        if receive_shadow:
            flags |= WFLAG_RECEIVE_SHADOW
        if textured and use_uv16:
            flags |= WFLAG_UV16
        if double_sided:
            flags |= WFLAG_DOUBLE_SIDED
        if flat:
            flags |= WFLAG_FLAT

        mid = len(mat_descs)
        mat_map[full_key] = mid
        mat_descs.append((pcw, isp, mat_tsp, 0, tex_group, tex_slot, tex_index, list_id, flags))
        return mid

    blocks, cells = [], []
    centers = bytearray()
    for g, item, light in placements:
        target, mid, x, y, z, rx, ry, rz, sx, sy, sz = item
        matrix = mat_mul(mat_translate(x, y, z), mat_rot_xyz(rx, ry, rz))
        if (sx, sy, sz) != (1, 1, 1):
            matrix = mat_mul(matrix, mat_scale(sx, sy, sz))
        punch = mid in spec['punch_ids'].get(g, ())
        receive_shadow = not punch or spec.get('punch_shadows', True)
        casters = volumes if receive_shadow else ()
        start = len(cells)
        counts = [0, 0]
        for far, table in enumerate(models[g]):
            if not table[mid]:
                continue
            # Bit 8 of the texture group selects the live LOD texture list.
            raw_meshes = extract_meshes(data, table[mid], matrix, g | (far << 8),
                                        mid, punch, light=light)
            no_depth = g in spec.get('no_depth_groups', ())
            meshes = []
            for center, buckets in raw_meshes:
                if not buckets:
                    continue
                if meshes and (no_depth or meshes[-1][0] == center):
                    prev_buckets = meshes[-1][1]
                    for mkey, strips in buckets:
                        if prev_buckets and prev_buckets[-1][0] == mkey:
                            prev_buckets[-1][1].extend(strips)
                        else:
                            prev_buckets.append((mkey, list(strips)))
                else:
                    meshes.append((center, [(k, list(s)) for k, s in buckets]))
            for center, buckets in meshes:
                buckets = coalesce_opaque_buckets(buckets)
                refs = [[], [], []]
                max_r2 = 0.0
                for key, strips in buckets:
                    if far and casters:
                        pts = [v[:3] for s, _ in strips for v in s]
                        sh = False
                        if pts:
                            inv = 1.0 / len(pts)
                            cent = (
                                sum(p[0] for p in pts) * inv,
                                sum(p[1] for p in pts) * inv,
                                sum(p[2] for p in pts) * inv,
                            )
                            sh = any(point_in_mesh(cent, v) for v in casters)
                        f = SHADOW_FACTOR if sh else 1.0
                        lit = [
                            ([(*v[:5], pack_argb(v[5] * f, v[6] * f, v[7] * f, v[8])) for v in s], r)
                            for s, r in strips
                        ]
                    else:
                        lit = lit_strips(strips, casters, stats)
                    for block in pack_blocks(lit, key, receive_shadow):
                        for px, py, pz in block['positions']:
                            r2 = (px - center[0]) ** 2 + (py - center[1]) ** 2 + (pz - center[2]) ** 2
                            if r2 > max_r2:
                                max_r2 = r2
                        block['mat_id'] = get_mat_id(key, (block['corner_mode'] & 0xFF) != 0, receive_shadow)
                        refs[block['list']].append(len(blocks))
                        blocks.append(block)
                if any(refs):
                    # A zero radius opts out of sphere rejection. Saturating
                    # an oversized bound would shrink the visible mesh.
                    rad = math.ceil(math.sqrt(max_r2) + 0.5)
                    if rad > 32767:
                        rad = 0
                    cells.append((refs, (rad << 1) | far, 0))
                    centers.extend(struct.pack('<3f', *center))
                    counts[far] += 1
        if len(cells) > start:
            tag = _mesh_range(target, g, counts)
            for i in range(start, len(cells)):
                refs, variant, _ = cells[i]
                cells[i] = refs, variant, tag
    if not cells:
        return None
    blob = shnw.encode(blocks, mat_descs, cells, uv16_pack)
    # The optional application data follows the standard SHNW payload.
    struct.pack_into('<I', blob, 52, len(blob))
    blob.extend(centers)
    struct.pack_into('<I', blob, 8, len(blob))
    return blob


def alternatives(stage, image, entries, rows):
    if stage == 1:
        last = entries['stage1_group5_cells']
        splits = struct.unpack_from('<12I', image, last.address + last.size - LOAD_ADDRESS)
        if splits[:4] != SPLIT_CELLS:
            raise ValueError('unexpected Shibuya split directory')
        for cell, a, b in zip(splits[:4], splits[4:8], splits[8:]):
            if rows[cell] not in (a, b):
                raise ValueError('unexpected Shibuya split row')
            yield cell, b if rows[cell] == a else a
    else:
        yield from scenery_cells.overrides(image, stage, entries, rows)


def build_stage(stage_num, image_path, afs_path, bake_shadows=False):
    spec = STAGE_SPECS[stage_num]
    image = image_path.read_bytes()
    data = extract_afs_entry0(afs_path.read_bytes())
    entries = {e.name: e for e in scenery_cells.stage_entries()
               if e.name.startswith(f'stage{stage_num}_group')}
    volumes = []
    if bake_shadows and spec['shadow']:
        volumes = extract_shadow_volumes(image, data, entries, *spec['shadow'])
    lights = load_stage_lights(image, stage_num, spec['cells'])
    group_cells, models = {}, {}
    for g, _ in spec['groups']:
        prefix = f'stage{stage_num}_group{g}_'
        models[g] = [load_table(image, entries, prefix + kind)
                     for kind in ('models', 'lod_models') if prefix + kind in entries]
        group_cells[g] = load_table(image, entries, prefix + 'cells')

    def read_row_placements(addr, kind):
        items = []
        if not addr:
            return items
        pos = addr - BASE
        if pos < 0 or pos >= len(data):
            return items
        indirect = (kind == 'list')
        scaled = (kind == 'scaled_row')
        while True:
            if indirect:
                ptr = struct.unpack_from('<I', data, pos)[0]
                if not ptr:
                    break
                target = ptr - BASE
                pos += 4
            else:
                idx = struct.unpack_from('<i', data, pos)[0]
                if idx < -1:
                    break
                target = pos
                pos += SCALED_PLACEMENT.size if scaled else PLACEMENT.size
            if scaled:
                idx, x, y, z, rx, ry, rz, sx, sy, sz = SCALED_PLACEMENT.unpack_from(data, target)
            else:
                idx, x, y, z, rx, ry, rz = PLACEMENT.unpack_from(data, target)
                sx, sy, sz = 1.0, 1.0, 1.0
            if idx >= 0:
                items.append((target, idx, x, y, z, rx, ry, rz, sx, sy, sz))
        return items

    split_group = 3 if stage_num == 1 else 2
    splits = list(alternatives(stage_num, image, entries, group_cells[split_group]))
    count = spec['cells']
    # A bank is a complete ordered row set for one live cell variant.
    # The variant can replace a row in the middle of an ordered draw.
    variants = [(c, None) for c in range(count)] + splits
    refs = [[] for _ in variants]
    payloads = []
    stats = dict(
        splits=0,
        shadowed_tris=0,
        min_edge=spec.get('shadow_min_edge', 200.0),
        max_cuts=spec.get('shadow_max_cuts', 2),
    )
    total = 0
    for c, (original, replacement) in enumerate(variants):
        placements = []
        for g, kind in spec['groups']:
            row = (replacement if g == split_group and replacement is not None
                   else group_cells[g][original])
            for item in read_row_placements(row, kind):
                placements.append((g, item, lights[original]))
        total += len(placements)
        blob = encode_bank(placements, models, data, spec, volumes, stats)
        if blob:
            refs[c].append(len(payloads))
            payloads.append(blob)
    print(f"{spec['name']}: {len(payloads)} banks, {total} placements, "
          f"{len(splits)} mission variants, {sum(map(len, payloads)):,} bytes")
    return dict(stage=stage_num, cells=count, refs=refs, splits=splits, banks=payloads, volumes=volumes)


SECTOR = 2048
# Geometry only. Headers and stamps are sized separately in the link.
CACHE_SECTORS = 480
VISIBILITY = {1: 'shibuya/visibility_data', 2: 'kogane/cells', 3: 'benten/visibility',
              5: 'bantam/visibility', 6: 'grind_square/visibility'}


def visibility(stage, image):
    import re
    entry = next(e for e in content.entries() if e.name == f'stage{stage}_visible')
    ids = struct.unpack_from(f'<{entry.count}i', image, entry.address - LOAD_ADDRESS)
    path = Path('src/stages') / (VISIBILITY[stage] + '.c')
    starts = re.findall(r'CELL\((\d+)\)', path.read_text())
    if len(starts) != STAGE_SPECS[stage]['cells']:
        raise ValueError(f'unexpected cell table in {path}')
    for cell, start in enumerate(map(int, starts)):
        yield {cell, *ids[start:ids.index(-1, start)]}


def peak_sectors(world, image, *, experimental=False):
    # Enumerate combinations for only the visible mission variants.
    sizes = [(len(b) + SECTOR - 1) // SECTOR for b in world['banks']]
    refs = world['refs']
    peak = 0
    sets = list(visibility(world['stage'], image))
    if world['stage'] == 6:
        sets.append(set(range(world['cells'])))
    for cells in sets:
        choices = [cells]
        for i, (c, _) in enumerate(world['splits']):
            if c in cells:
                choices += [s - {c} | {world['cells'] + i} for s in choices]
        for variant in choices:
            peak = max(peak, sum(sizes[i] for i in {b for c in variant for b in refs[c]}))
    if peak > CACHE_SECTORS and experimental:
        print(f"  Experimental shadow cuts need {peak * 2} KiB. "
              f"Sets over {CACHE_SECTORS * 2} KiB will use the fallback.")
        return CACHE_SECTORS
    if peak > CACHE_SECTORS:
        raise ValueError(f"stage {world['stage']} needs {peak} sectors, limit {CACHE_SECTORS}")
    return peak


def _voxelize_8x4x8(vol: ShadowVolume, ilow, ihigh) -> list[int]:
    lx, ly, lz = float(ilow[0]), float(ilow[1]), float(ilow[2])
    dx = max(1e-4, (ihigh[0] - ilow[0]) / 8.0)
    dy = max(1e-4, (ihigh[1] - ilow[1]) / 4.0)
    dz = max(1e-4, (ihigh[2] - ilow[2]) / 8.0)
    tlist = []
    for a, b, c in vol.tris:
        miny, maxy = min(a[1], b[1], c[1]), max(a[1], b[1], c[1])
        minz, maxz = min(a[2], b[2], c[2]), max(a[2], b[2], c[2])
        e1x, e1y, e1z = b[0] - a[0], b[1] - a[1], b[2] - a[2]
        e2x, e2y, e2z = c[0] - a[0], c[1] - a[1], c[2] - a[2]
        det = e1z * e2y - e1y * e2z
        if abs(det) < 1e-8:
            continue
        tlist.append((miny, maxy, minz, maxz, a[0], a[1], a[2],
                      e1x, e1y, e1z, e2x, e2y, e2z, 1.0 / det))
    words = [0] * 8
    for iy in range(4):
        py = ly + (iy + 0.50137) * dy
        for iz in range(8):
            pz = lz + (iz + 0.50293) * dz
            xs = []
            for miny, maxy, minz, maxz, ax, ay, az, e1x, e1y, e1z, e2x, e2y, e2z, inv_det in tlist:
                if py < miny or py > maxy or pz < minz or pz > maxz:
                    continue
                sy = py - ay
                sz = pz - az
                u = (sz * e2y - sy * e2z) * inv_det
                if u < 0.0 or u > 1.0:
                    continue
                v = (sy * e1z - sz * e1y) * inv_det
                if v < 0.0 or u + v > 1.0:
                    continue
                xs.append(ax + u * e1x + v * e2x)
            if not xs:
                continue
            byte_val = 0
            for ix in range(8):
                px = lx + (ix + 0.5) * dx
                hits = sum(1 for xh in xs if xh > px + 1e-5)
                if hits & 1:
                    byte_val |= 1 << ix
            if byte_val:
                words[(iy << 1) | (iz >> 2)] |= byte_val << ((iz & 3) * 8)
    return words


def _emit_shadow_fields(stage_volumes: dict[int, list[ShadowVolume]]) -> list[str]:
    out = [
        '#ifdef SHINE_SHADOW_FIELD_DATA',
        '#define SHINE_HAVE_SHADOW_FIELDS 1',
        'typedef struct { int8_t nx, ny, nz, pad; float d; } ShineShadowPlane;',
        'typedef struct { int16_t low[3], high[3]; uint16_t offset, plane_count; } ShineStageShadowVol;',
        'typedef struct {',
        '    float min_x, min_z, inv_cell_x, inv_cell_z;',
        '    const uint16_t *grid_offsets;',
        '    const uint16_t *grid_ids;',
        '    const ShineStageShadowVol *vols;',
        '    const ShineShadowPlane *planes;',
        '    const uint32_t *voxels;',
        '    unsigned vol_count;',
        '} ShineShadowField;',
    ]
    field_entries = []
    for stage, vols in sorted(stage_volumes.items()):
        if not vols:
            continue
        min_x = min(v.low[0] for v in vols) - 1.0
        max_x = max(v.high[0] for v in vols) + 1.0
        min_z = min(v.low[2] for v in vols) - 1.0
        max_z = max(v.high[2] for v in vols) + 1.0
        inv_cx = 16.0 / max(16.0, max_x - min_x)
        inv_cz = 16.0 / max(16.0, max_z - min_z)

        grid = [[] for _ in range(256)]
        vol_rows = []
        plane_rows = []
        voxel_words = []
        voxel_blocks = 0

        for vi, vol in enumerate(vols):
            ilow = tuple(max(-32767, min(32766, int(math.floor(vol.low[k])))) for k in range(3))
            ihigh = tuple(max(ilow[k] + 1, min(32767, int(math.ceil(vol.high[k])))) for k in range(3))
            gx0 = max(0, min(15, int((ilow[0] - min_x) * inv_cx)))
            gx1 = max(0, min(15, int((ihigh[0] - min_x) * inv_cx)))
            gz0 = max(0, min(15, int((ilow[2] - min_z) * inv_cz)))
            gz1 = max(0, min(15, int((ihigh[2] - min_z) * inv_cz)))
            for gz in range(gz0, gz1 + 1):
                for gx in range(gx0, gx1 + 1):
                    grid[(gz << 4) | gx].append(vi)

            if vol.is_convex:
                pstart = len(plane_rows)
                pts = [p for t in vol.tris for p in t]
                for nx, ny, nz, _d in vol.planes:
                    qnx = max(-127, min(127, int(round(nx * 127.0))))
                    qny = max(-127, min(127, int(round(ny * 127.0))))
                    qnz = max(-127, min(127, int(round(nz * 127.0))))
                    if qnx == 0 and qny == 0 and qnz == 0:
                        continue
                    qd = -max(qnx * vx + qny * vy + qnz * vz for vx, vy, vz in pts)
                    plane_rows.append(f'    {{{qnx}, {qny}, {qnz}, 0, {qd:.4f}f}},')
                pcount = len(plane_rows) - pstart
                if pcount > 0:
                    vol_rows.append(
                        f'    {{{{{ilow[0]}, {ilow[1]}, {ilow[2]}}}, '
                        f'{{{ihigh[0]}, {ihigh[1]}, {ihigh[2]}}}, {pstart}u, {pcount}u}},'
                    )
                    continue

            vidx = voxel_blocks
            voxel_blocks += 1
            voxel_words.extend(_voxelize_8x4x8(vol, ilow, ihigh))
            vol_rows.append(
                f'    {{{{{ilow[0]}, {ilow[1]}, {ilow[2]}}}, '
                f'{{{ihigh[0]}, {ihigh[1]}, {ihigh[2]}}}, {vidx}u, 0u}},'
            )

        goff = [0]
        gids = []
        for cell_list in grid:
            gids.extend(cell_list)
            goff.append(len(gids))

        out.append(f'static const uint16_t shadow_goff{stage}[257] = {{')
        for k in range(0, len(goff), 16):
            out.append('    ' + ', '.join(map(str, goff[k:k + 16])) + ',')
        out.append('};')
        out.append(f'static const uint16_t shadow_gids{stage}[{max(1, len(gids))}] = {{')
        for k in range(0, len(gids), 16):
            out.append('    ' + ', '.join(map(str, gids[k:k + 16])) + ',')
        if not gids:
            out.append('    0,')
        out.append('};')
        out.append(f'static const ShineStageShadowVol shadow_vols{stage}[{len(vol_rows)}] = {{')
        out.extend(vol_rows)
        out.append('};')
        if plane_rows:
            out.append(f'static const ShineShadowPlane shadow_planes{stage}[{len(plane_rows)}] = {{')
            out.extend(plane_rows)
            out.append('};')
        if voxel_words:
            out.append(f'static const uint32_t shadow_voxels{stage}[{len(voxel_words)}] = {{')
            for k in range(0, len(voxel_words), 8):
                out.append('    ' + ', '.join(f'0x{w:08x}u' for w in voxel_words[k:k + 8]) + ',')
            out.append('};')
        planes_sym = f'shadow_planes{stage}' if plane_rows else 'NULL'
        voxels_sym = f'shadow_voxels{stage}' if voxel_words else 'NULL'
        field_entries.append(
            f'    [{stage}] = {{{min_x:.4f}f, {min_z:.4f}f, {inv_cx:.8f}f, {inv_cz:.8f}f, '
            f'shadow_goff{stage}, shadow_gids{stage}, shadow_vols{stage}, '
            f'{planes_sym}, {voxels_sym}, {len(vol_rows)}u}},'
        )
    out.append('static const ShineShadowField shine_shadow_fields[7] = {')
    out.extend(field_entries)
    out.append('};')
    out.append('#endif')
    return out


def pack_worlds(image, assets, out, include, *, bake_shadows=True):
    """Retain the retail AFS directory, members and names verbatim.
    The game reads the sector-aligned appendix directly through GDFS."""
    from zlib import crc32
    raw = bytearray((assets / 'STAGECHK.AFS').read_bytes())
    raw.extend(bytes(-len(raw) % SECTOR))
    lines, stages = [], []
    stage_volumes = {}
    max_banks = max_headers = max_blocks = max_meshes = 1
    for stage, spec in STAGE_SPECS.items():
        world = build_stage(stage, image, assets / spec['afs'], bake_shadows)
        stage_volumes[stage] = world.get('volumes', [])
        peak = peak_sectors(world, image.read_bytes())
        print(f'  Peak ordinary set including LOD and mission variants: {peak * 2} KiB')
        banks = world['banks']
        max_banks = max(max_banks, len(banks))
        headers = blocks = 0
        lines.append(f'static const ShineBank banks{stage}[] = {{')
        for b in banks:
            nb, nm, nc = struct.unpack_from('<3I', b, 16)
            max_meshes = max(max_meshes, nc)
            sectors = (len(b) + SECTOR - 1) // SECTOR
            tag = crc32(b)
            struct.pack_into('<I', b, 56, tag)
            lines.append(f'    {{{len(raw)//SECTOR}, {sectors}, {nb}, {nm}, '
                         f'{blocks}, {headers}, 0x{tag:08x}u}},')
            raw.extend(b)
            raw.extend(bytes(-len(b) % SECTOR))
            headers += nm
            blocks += nb
        max_headers = max(max_headers, headers)
        max_blocks = max(max_blocks, blocks)
        lines.append('};')
        offsets, refs = [0], []
        for ids in world['refs']:
            refs.extend(ids)
            offsets.append(len(refs))
        for name, values in [('offsets', offsets), ('ids', refs)]:
            if any(not 0 <= v <= 65535 for v in values):
                raise ValueError(f'stage {stage} {name} exceeds 16-bit indexing')
            lines.append(f'static const uint16_t {name}{stage}[] = {{')
            for k in range(0, len(values), 16):
                lines.append('    ' + ', '.join(map(str, values[k:k+16])) + ',')
            lines.append('};')
        splits = world['splits']
        if splits:
            lines.append(f'static const ShineVariant variants{stage}[] = {{')
            for cell, addr in splits:
                lines.append(f'    {{{cell}, 0x{addr-BASE:x}u}},')
            lines.append('};')
        variants = f'variants{stage}' if splits else 'NULL'
        stages.append(f'    [{stage}] = {{banks{stage}, offsets{stage}, ids{stage}, {variants}, '
                      f'{len(banks)}, {world["cells"]}, {len(splits)}, {peak}}},')
    if max(max_banks, max_blocks, max_headers, max_meshes, len(raw)//SECTOR) > 65535:
        raise ValueError('SHNW directory exceeds 16-bit indexing')
    lines += ['static const ShineDistrict shine_districts[7] = {', *stages, '};',
              f'#define SHINE_MAX_BANKS {max_banks}',
              f'#define SHINE_MAX_HEADERS {max_headers}',
              f'#define SHINE_MAX_BLOCKS {max_blocks}',
              f'#define SHINE_MAX_MESHES {max_meshes}',
              f'#define SHINE_BAKED_SHADOWS {int(bake_shadows)}']
    if bake_shadows:
        lines += _emit_shadow_fields(stage_volumes)
    lines.append('')
    out.mkdir(parents=True, exist_ok=True)
    include.mkdir(parents=True, exist_ok=True)
    (out / 'STAGECHK.AFS').write_bytes(raw)
    (include / 'shine_worlds_meta.inc').write_text('\n'.join(lines))


if __name__ == '__main__':
    import assets
    import disc
    from dc import OUT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--image', type=Path, default=disc.ORIG / disc.RELEASE.game)
    parser.add_argument('--assets', type=Path, default=assets.OUTPUT / 'JETRADIO')
    parser.add_argument('--out-dir', type=Path, default=OUT)
    parser.add_argument('--bake-shadows', dest='bake_shadows', action='store_true', default=True,
                        help='bake static city shadows offline into SHNW banks (default)')
    parser.add_argument('--no-bake-shadows', dest='bake_shadows', action='store_false',
                        help='keep live city modifier shadow lists')
    args = parser.parse_args()
    pack_worlds(args.image, args.assets, args.out_dir, args.out_dir / 'include',
                bake_shadows=args.bake_shadows)
