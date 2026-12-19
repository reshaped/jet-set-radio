"""Run the projection and strip kernels against scalar references on the SH-4 machine."""
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_zam as zam

SOURCE = r'''
#include <shine/project.h>
#include <shine/pvr/cel.h>
#include <shine/pvr/lit.h>
#include "world_stream.h"
#include "world_cull.h"

unsigned front_code(const float *v) {
    return world_front_code(v[0], v[1], v[2], v[3]);
}
unsigned cut_code(const float *v) {
    return world_cut_code(v[0], v[1], v[2], v[3], v[4]);
}
unsigned strip_code(const uint8_t *src, unsigned stride, uint32_t eol,
                    const uint32_t *codes) {
    unsigned n, common;
    const uint8_t *end = world_scan_strip(src, stride, eol, codes, &n, &common);
    return end != src + n*stride ? ~0U : (common<<16) | n;
}
unsigned cull(const ShineWorldBlock *b, const float planes[6][4], float *out) {
    FrustumHit h = world_cull_extents(b, planes);
    out[0] = h.pz;
    out[1] = h.min_z;
    return h.vis;
}
unsigned cull_reference(const ShineWorldBlock *b, const float planes[5][4], float *out) {
    shz_vec3_t center = shz_vec3_scale(shz_vec3_add(shine_load3(b->low),
                                                   shine_load3(b->high)), .5f);
    FrustumHit h = world_cull_bounds(shz_xmtrx_transform_point3(center),
                                     shine_load3(b->axis), planes);
    out[0] = h.pz;
    out[1] = h.min_z;
    return h.vis;
}

uint32_t *modifier(uint32_t *sq, const float *a, const float *b, const float *c) {
    return shine_sq_emit_modifier(sq, a, b, c);
}
uint32_t *side(uint32_t *sq, const float *p, uint32_t last, uint32_t isp) {
    return shine_sq_emit_modifier_side(sq, p, p+4, p+8, p+12, last, isp);
}
uint32_t *screen_span(uint32_t *sq, const ShineScreenPos *pos, const void *src,
                      unsigned count, const uint32_t *palette) {
    return world_screen_span(sq, pos, src, count, palette);
}
uint32_t *direct_span(uint32_t *sq, const ShineWorldPos *pos, const void *src,
                      unsigned count, const uint32_t *palette) {
    return world_direct_span(sq, pos, src, count, palette, 323.25f, 239.75f, false);
}
uint32_t *linear_span(uint32_t *sq, const ShineWorldPos *pos, const void *src,
                      unsigned count, const uint32_t *palette) {
    return world_direct_span(sq, pos, src, count, palette, 323.25f, 239.75f, true);
}
void span_reference(const ShineWorldPos *src, float *out, unsigned n) {
    for (; n; --n, ++src, out += 4) {
        shz_vec3_t p = shz_xmtrx_transform_point3(shine_load3(&src->x));
        float inv = shz_invf_fsrra(p.z);
        out[0] = shz_fmaf(inv, p.x, 323.25f);
        out[1] = shz_fmaf(inv, p.y, 239.75f);
        out[2] = inv;
        out[3] = p.z;
    }
}
void position_pairs(const ShineWorldPos *src, ShineScreenPos *out, unsigned n) {
    world_project_pairs(src, out, n, 323.25f, 239.75f);
}

uint32_t *outline(uint32_t *sq, const ShineCelPoint *points,
                  const int16_t *indices, unsigned n) {
    return shine_sq_emit_outline(sq, points, indices, n, 0xff010203);
}
uint32_t *reference_outline(uint32_t *sq, const ShineCelPoint *points,
                            const int16_t *indices, unsigned n) {
    return shine_sq_emit_unlit_scalar(sq, points, indices, n, 0xff010203, 0.f);
}
uint32_t *unlit_uv(uint32_t *sq, const ShineCelPoint *points,
                 const int16_t *src, unsigned n, float unit) {
    return shine_sq_emit_unlit_uv(sq, points, src, n, 0xff010203, unit);
}
uint32_t *reference_unlit_uv(uint32_t *sq, const ShineCelPoint *points,
                           const int16_t *src, unsigned n, float unit) {
    return shine_sq_emit_unlit_scalar(sq, points, src, n, 0xff010203, unit);
}
uint32_t *face(uint32_t *sq, const ShineProjection *view,
               const ShineCelCorner *tri, const ShineCelCut *prior, ShineCelCut *save) {
    static const uint32_t colors[2] = {0xff123456, 0xffabcdef};
    return shine_sq_emit_cel_face(sq, view, tri, colors, prior, save);
}
static const uint32_t paint[2] = {0xff123456, 0xffabcdef};
static const ShineProjection shades = {421.5f, -326.f, 320.f, 240.f};
uint32_t *lit_strips(uint32_t *sq, const ShineCelPoint *points,
                     const int16_t *src, unsigned n, float unit) {
    return shine_sq_emit_cel_strips(sq, points, src, n, unit, paint, &shades);
}
uint32_t *gloss_strips(uint32_t *sq, const ShineGlossPoint *points,
                       const int16_t *src, unsigned n, float mirror) {
    return shine_sq_emit_gloss_strips(sq, points, src, n, .375f, mirror);
}
uint32_t *lit_strips_reference(uint32_t *sq, const ShineCelPoint *points,
                               const int16_t *src, unsigned n, float unit) {
    return shine_sq_emit_cel_strips_scalar(sq, points, src, n, unit, paint, &shades);
}
uint32_t *cut(uint32_t *sq, const ShineProjection *view,
              const ShineCelCorner *edge, ShineCelCut *out) {
    return shine_sq_emit_cel_cut(sq, view, edge, edge+1, 0xff102030, out);
}
void cut_reference(const ShineProjection *view, const ShineCelCorner *edge,
                   ShineCelCut *out) {
    const ShineCelPoint *p = edge[0].point, *q = edge[1].point;
    float t = p->intensity / (p->intensity - q->intensity);
    float z = shz_lerpf(p->z, q->z, t);
    float inv = z > 1.0e-5f ? 1.0f / z : 1.0f;
    out->x = shz_lerpf(p->x, q->x, t) * view->scale_x * inv + view->cx;
    out->y = shz_lerpf(p->y, q->y, t) * view->scale_y * inv + view->cy;
    out->ooz = inv;
    out->u = shz_lerpf(edge[0].u, edge[1].u, t);
    out->v = shz_lerpf(edge[0].v, edge[1].v, t);
}
unsigned unlit(const ShineProjection *view, const float *xyz, float *out,
               unsigned n) {
    return shine_project_unlit(view, xyz, out, n, -1.0e6f);
}
unsigned unlit_reference(const ShineProjection *view, const float *xyz,
                         float *out, unsigned n) {
    unsigned clipped = 0;
    for (; n; --n, xyz += 3, out += 4) {
        shz_vec3_t p = shz_xmtrx_transform_point3(shine_load3(xyz));
        float ooz = (p.z != 0.0f) ? 1.0f / p.z : -1.0e6f;
        out[0] = shz_fmaf(ooz, shz_opaquef(p.x * view->scale_x), view->cx);
        out[1] = shz_fmaf(ooz, shz_opaquef(p.y * view->scale_y), view->cy);
        out[2] = ooz;
        out[3] = 1.0f;
        clipped += !(p.z > 1.0f);
    }
    return clipped;
}
uint32_t *samples(uint32_t *sq, const float *points,
                  const ShineLitSample *packed, unsigned n) {
    return shine_sq_emit_lit_samples(sq, points, packed, n);
}
uint32_t *strips(uint32_t *sq, const float *points, const int16_t *src, unsigned n) {
    return shine_sq_emit_lit_strips(sq, points, src, n, true, 1.0f/1024);
}

int gloss(const ShineProjection *view, const float *input, ShineGlossPoint *out,
          unsigned n) {
    return shine_project_gloss(view, shz_vec3_init(.5f, -.25f, .75f),
                               input, out, n, -1.0e6f);
}
int gloss_reference(const ShineProjection *view, const float *input, ShineGlossPoint *out,
                    unsigned n) {
    int clipped = 0;
    for (; n; --n, ++out, input += 6) {
        shz_vec3_t p = shz_xmtrx_transform_point3(shine_load3(input));
        shz_vec3_t v = shz_xmtrx_transform_vec3(shine_load3(input + 3));
        float z = p.z == 0 ? -1.0e6f : 1.0f / p.z;
        out->z = p.z;
        out->x = shz_fmaf(z, shz_opaquef(p.x * view->scale_x), view->cx);
        out->y = shz_fmaf(z, shz_opaquef(p.y * view->scale_y), view->cy);
        out->ooz = z;
        float i = shz_vec3_dot(v, shz_vec3_init(.5f, -.25f, .75f));
        float q = i*i;
        q *= q; q *= q; q *= q;
        out->inten = i; out->spec = q*i;
        out->nx = v.x; out->ny = v.y;
        clipped += !(p.z > 1);
    }
    return clipped;
}
int cel(const ShineProjection *view, const float *input, ShineCelPoint *out,
        unsigned n) {
    return shine_project_cel(view, shz_vec4_init(.5f, -.25f, .75f, -.125f),
                             input, out, n);
}
int lit(const ShineProjection *view, const float *input, float *out,
        unsigned n) {
    return shine_project_lit(view, shz_vec4_init(.5f, -.25f, .75f, -.125f),
                             input, out, n, 1.0f);
}
int reference(const ShineProjection *view, const float *input,
              ShineCelPoint *out, unsigned n) {
    int clipped = 0;
    for (; n; --n, input += 6, ++out) {
        shz_vec3_t p = shz_xmtrx_transform_point3(shine_load3(input));
        float i = shz_fipr(.5f, -.25f, .75f, -.125f,
                           input[3], input[4], input[5], 1.0f);
        float ooz = 1.0f / p.z;
        out->lit = i > 0;
        out->sx = shz_fmaf(ooz, shz_opaquef(p.x * view->scale_x), view->cx);
        out->sy = shz_fmaf(ooz, shz_opaquef(p.y * view->scale_y), view->cy);
        out->ooz = ooz;
        out->intensity = i;
        out->x = p.x; out->y = p.y; out->z = p.z;
        clipped += !(p.z > 1.0f);
    }
    return clipped;
}
'''


@unittest.skipUnless(zam.SH_PREFIX, 'sh-elf toolchain unavailable')
class JointTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        folder = tempfile.TemporaryDirectory()
        cls.addClassCleanup(folder.cleanup)
        work = Path(folder.name)
        probe, elf = work/'joint.c', work/'joint.elf'
        probe.write_text(SOURCE)
        gcc = zam.SH_PREFIX + 'gcc'
        flags = [s for s in zam.dc_gcc.switches(Path('engine/dc/ninja_cnk.c'), work)
                 if s not in zam.dc_gcc.LTO]
        builtin = subprocess.check_output([gcc, '-print-file-name=include'], text=True).strip()
        subprocess.run([gcc, *flags, '-Iexternal/shine/src/pvr', '-nostdinc', '-idirafter', builtin, '-nostdlib',
                        '-Wl,-Ttext=0x0c010000,-e,_cel', probe, '-lgcc', '-o', elf], check=True)
        nm = subprocess.check_output([zam.SH_PREFIX+'nm', '--defined-only', elf], text=True)
        cls.entry = {fields[2]: int(fields[0], 16) for line in nm.splitlines()
                     if len(fields := line.split()) == 3}
        cls.m = zam.ExtendedMachine(zam.build_console(work))
        cls.m.load_elf(zam.SH_PREFIX+'objdump', elf)

    def test_lighting_projection_and_cache_lines(self):
        m = self.m
        rng = random.Random(42)
        view, src, ref = 0x8c100000, 0x8c100040, 0x8c110000
        m.write_floats(view, [421.5, -326.0, 320.0, 240.0])
        points = [(-1.0, 1.0, z, x, 0.0, 0.0)
                  for z, x in ((1.0, .25), (.5, -1), (-6.0, 2))]
        points.extend([rng.uniform(-4, 4) for _ in range(6)] for _ in range(62))
        m.write_floats(src, [x for point in points for x in point])
        for count in (0, 1, 2, 3, 7, 16, 65):
            matrix = zam.mat_identity() if count <= 3 else [rng.uniform(-2, 2) for _ in range(16)]
            xm = [zam.f32_to_bits(x) for x in matrix]
            m.xmtrx[:] = xm
            for name, stride in (('_cel', 32), ('_lit', 16), ('_gloss', 32)):
                reference = '_gloss_reference' if name == '_gloss' else '_reference'
                clipped = m.run(self.entry[reference], (view, src, ref, count))
                for dest in (0x8c120000, 0x8c120004, 0xac130000, 0x7c001000):
                    with self.subTest(name=name, count=count, dest=hex(dest)):
                        end = dest + stride * count
                        for ptr in range(dest-4, end+4, 4):
                            m.store(ptr, 0xdeadbeef)
                        actual = m.run(self.entry[name], (view, src, dest, count))
                        self.assertEqual(actual, clipped)
                        self.assertEqual(m.xmtrx, xm)
                        lines = list(range(dest, end, 32)) if stride == 32 and dest == 0x8c120000 else []
                        self.assertEqual(m.movca_addrs, lines)
                        self.assertEqual(m.load(dest-4), 0xdeadbeef)
                        self.assertEqual(m.load(end), 0xdeadbeef)
                        for i in range(count):
                            expected = [m.load(ref + i*32 + k*4) for k in range(8)]
                            if name == '_lit':
                                bright = max(-.125, zam.bits_to_f32(expected[4]))
                                expected = [*expected[1:4], zam.f32_to_bits(bright)]
                            words = [m.load(dest + i*stride + k*4) for k in range(stride//4)]
                            self.assertEqual(words, expected)

    def test_gloss_zero_depth(self):
        m = self.m
        view, src, dst, ref = 0x8c100000, 0x8c100040, 0x8c110000, 0x8c120000
        m.xmtrx[:] = [zam.f32_to_bits(x) for x in zam.mat_identity()]
        m.write_floats(view, [320., 240., 320., 240.])
        m.write_floats(src, [1., -2., 0., 0., 1., 0., -1., 2., 4., 1., 0., 0.])
        self.assertEqual(m.run(self.entry['_gloss'], (view, src, dst, 2)), 1)
        m.run(self.entry['_gloss_reference'], (view, src, ref, 2))
        self.assertEqual([m.load(dst + 4*i) for i in range(16)],
                         [m.load(ref + 4*i) for i in range(16)])

    def test_gloss_strip_runs(self):
        m = self.m
        points, src = 0x8c100000, 0x8c400002
        rng = random.Random(29802)
        ids = [0, 4, 128, 65535, 3, 32768, 7, 10]
        for case in range(32):
            sq = 0x0c380000 + (case & 1)*32
            mirror = -1 if case & 2 else 1
            vertices = {}
            for j, index in enumerate(ids):
                x, y = (j//2, j%2) if case < 4 else (rng.randrange(-3, 5), rng.randrange(-3, 5))
                i, spec = rng.randint(-8, 8)/8, j/16
                m.write_floats(points+32*index, [8, x, y, .125, i, spec, 0, 0])
                vertices[index] = (x, y, .125, 0, 0, .375+max(i, 0), spec)
            lengths = [8, -8, 3, -4, 2] if case else []
            packed, expected = [], []
            for n in lengths:
                order = ids[:abs(n)] if case < 4 else rng.choices(ids, k=abs(n))
                packed.extend([n, *order])
                # Build chains of consecutive front faces independently.
                first = None
                for j in range(len(order)-1):
                    visible = False
                    if j+2 < len(order):
                        (ax, ay), (bx, by), (cx, cy) = [vertices[i][:2] for i in order[j:j+3]]
                        area = (ax-cx)*(by-cy) - (ay-cy)*(bx-cx)
                        visible = area * mirror * n * (-1)**j < 0
                    if visible and first is None:
                        first = j
                    if not visible and first is not None:
                        for k in range(first, j+2):
                            expected.append(0xf0000000 if k == j+1 else 0xe0000000)
                            expected.extend(map(zam.f32_to_bits, vertices[order[k]]))
                        first = None
            for j, value in enumerate(packed):
                m.store_sized(src+2*j, value & 0xffff, 2)
            end = sq + 4*len(expected)
            for p in range(sq-4, end+4, 4):
                m.store(p, 0xdeadbeef)
            self.assertEqual(m.run(self.entry['_gloss_strips'], (sq, points, src, len(lengths)),
                                   (zam.f32_to_bits(mirror),)), end, case)
            self.assertEqual([m.load(p) for p in range(sq-4, end+4, 4)],
                             [0xdeadbeef, *expected, 0xdeadbeef], case)

    def test_modifier_body_straddles_queues(self):
        m = self.m
        a, b, c = 0x8c100004, 0x8c100030, 0x8c100078
        points = [-0., 482., 1., 0., 122., 1/4096, -8192., 0.5, 1/1024]
        for i, ptr in enumerate((a, b, c)):
            m.write_floats(ptr, points[3*i:3*i+3])
        for sq in (0x0c110000, 0x0c110020):
            for offset in range(-4, 68, 4):
                m.store(sq + offset, 0xdeadbeef)
            end = m.run(self.entry['_modifier'], (sq, a, b, c))
            self.assertEqual(end, sq + 64)
            expected = [0xdeadbeef, 0xf0000000, *map(zam.f32_to_bits, points)]
            self.assertEqual([m.load(p) for p in range(sq-4, end+4, 4)],
                             expected + [0xdeadbeef] * 7)

    def test_modifier_side(self):
        m = self.m
        src = 0x8c100004
        for sq in (0x0c110000, 0x0c110020):
            for header in (0, 0x81800040):
                for delta in (-1, 0, 1):
                    points = ((12., 2., 0.1), (12. + delta, 2., 0.125),
                              (196., 120., 0.5), (196. + delta, 120., 0.625))
                    for i, xyz in enumerate(points):
                        m.write_floats(src + i*16, xyz)
                    for addr in range(sq - 4, sq + 164, 4):
                        m.store(addr, 0xdeadbeef)
                    end = m.run(self.entry['_side'], (sq, src, header, 0x20000000))
                    indices = (0, 2, 1, 1, 2, 3) if delta > 0 else (0, 3, 1, 0, 2, 3)
                    def face(ids):
                        return [0xf0000000, *(zam.f32_to_bits(v) for i in ids for v in points[i]),
                                *([0xdeadbeef] * 6)]
                    expected = face(indices[:3])
                    if header:
                        expected.extend([header, 0x20000000] + [0xdeadbeef] * 6)
                    expected.extend(face(indices[3:]))
                    self.assertEqual(end, sq + len(expected) * 4)
                    self.assertEqual([m.load(p) for p in range(sq-4, end+4, 4)],
                                     [0xdeadbeef, *expected, 0xdeadbeef])

    def test_packed_uv_store_queue(self):
        import shine_crowd
        m = self.m
        src, points, sq = 0x8c100000, 0x8c110000, 0x0c120000
        expected = []
        for i, index in enumerate((0, 255, 5, 2, 8, 128, 44)):
            u, v, last = 10 + 501*i, -500 + 257*i, i in (2, 6)
            a, b = shine_crowd.sample(index, 0xf000 if last else 0xe000, u, v)
            m.store(src + 8*i, a)
            m.store(src + 8*i+4, b)
            x, y, z, intensity = i + .5, i*5., .125, i*.25
            m.write_floats(points + 16*index, [x, y, z, intensity])
            expected.append(0xf0000000 if last else 0xe0000000)
            expected.extend(map(zam.f32_to_bits, (x, y, z, u/1024, v/1024, intensity, intensity - 1)))
        for count in (0, 1, 7):
            end = sq + 32 * count
            m.store(end, 0xdeadbeef)
            actual = m.run(self.entry['_samples'], (sq, points, src, count))
            self.assertEqual(actual, end)
            self.assertEqual(m.load(end), 0xdeadbeef)
            self.assertEqual([m.load(a) for a in range(sq, end, 4)], expected[:count*8])
        with self.assertRaises(ValueError):
            shine_crowd.sample(0, 0xf000, 4097, 1)

    def test_strip_outcodes(self):
        m = self.m
        src, codes = 0x8c102004, 0x8c121000
        for x in (-1., 0., 4., 640., 641.):
            for y in (-1., 0., 4., 480., 481.):
                m.write_floats(src, [x, y, 640., 480.])
                expected = 512 | (x < 0) | ((x > 640) << 1) | ((y < 0) << 2) | ((y > 480) << 3)
                self.assertEqual(m.run(self.entry['_front_code'], (src,)), expected)
        for mask in range(16):
            m.write_floats(src, [-257 if mask & (1<<i) else -256 for i in range(4)] + [-256])
            self.assertEqual(m.run(self.entry['_cut_code'], (src,)), mask)
        rng = random.Random(27191)
        for stride, eol in ((8, 1<<12), (12, 1<<28), (16, 1<<28)):
            for n in (3, 4, 5, 12, 17, 128, 512):
                for high in (0, 16, 512):
                    table = [rng.randrange(16) | high for _ in range(128)]
                    if high == 16:
                        table = [(v & 15)<<5 | 16 for v in table]
                    for j, value in enumerate(table):
                        m.store(codes+4*j, value)
                    common = 0xffff
                    for i in range(n):
                        index = 127 if i == n-1 else rng.randrange(128)
                        word = (0x1fff0000 if stride == 8 else 0) | index<<4
                        m.store(src + stride*i, word | (eol if i == n-1 else 0))
                        common &= table[index]
                    self.assertEqual(m.run(self.entry['_strip_code'], (src, stride, eol, codes)),
                                     (common<<16) | n)

    def test_block_cull_planes(self):
        m = self.m
        rng = random.Random(85203)
        block, planes, out = 0x8c100000, 0x8c102000, 0x8c106000
        results = set()
        admitted = set()
        for case in range(512):
            if case < 32:
                # Near and side planes, including the asymmetric view and
                # the numerical margin around a box touching a plane.
                xm = zam.mat_identity()
                z = [.99899, .999, 1., 1.00399, 1.004, 1.01, 2., 3.][case % 8]
                xyz = [(0., 0., z), (-3*z, 0., z), (0., -2*z-.001, z),
                       (4*z+.0011, 0., z)][case // 8]
                ext = [0.]*3
                coeff = [0., 0., 1., 1., 1., 0., 3., 3., 1., 0., 4., 4.,
                         0., 1., 2., 2., 0., 1., 5., 5.]
            else:
                xm = [rng.uniform(-6, 6) for i in range(16)]
                xyz = [rng.uniform(-12, 12) for i in range(3)]
                ext = [rng.uniform(0, 8) for i in range(3)]
                coeff = [rng.uniform(.1, 9) for i in range(20)]
            m.xmtrx[:] = [zam.f32_to_bits(x) for x in xm]
            m.write_floats(block, [x+s*r for s in (-1, 1) for x, r in zip(xyz, ext)])
            m.write_floats(block+40, ext)
            m.write_floats(planes, coeff + [min(coeff[7], coeff[11]),
                                            min(coeff[15], coeff[19]), 2., 48.])
            m.store(block+60, 0x200)
            def classify(name):
                v = m.run(self.entry[name], (block, planes, out))
                self.assertEqual(m.xmtrx, [zam.f32_to_bits(x) for x in xm])
                return v, m.load(out), m.load(out+4)
            ref = classify('_cull_reference')
            results.add(ref[0])
            self.assertEqual(classify('_cull'), ref, case)
            for size, flags in ((96, 0x100), (97, 0x100), (4, 0x900), (16, 0x100)):
                m.store(block+24, 3 | size << 16)
                ground = size <= 16 and not (flags & 0x800)
                hint = (2 if ground else 1) if size <= 96 else 0
                m.store(block+60, 0x200 | flags | hint << 16)
                fast = classify('_cull')
                if fast[0] == 4:
                    admitted.add(hint)
                    self.assertIn(ref[0], (2, 3))
                    self.assertEqual(fast[1:], ref[1:])
                    self.assertLessEqual(size, 96)
                    minimum = 48 if size <= 16 and not (flags & 0x800) else 2
                    self.assertGreater(fast[2], zam.f32_to_bits(minimum))
                else:
                    self.assertEqual(fast, ref, (case, size, flags))
        self.assertEqual(results, {0, 1, 2, 3})
        self.assertEqual(admitted, {1, 2})

    def test_world_spans(self):
        m = self.m
        src, pos, projected = 0x8c100004, 0x8c110004, 0x8c120000
        lut, sq = 0x8c130000, 0x0c200000
        rng = random.Random(11)
        matrix = [412.75, 0.0, 0.0, 0.0, 0.0, -391.5, .025, 0.0,
                  .5, .125, 1.0, 0.0, 1.25, 3.0, 15.25, 1.0]
        xm = list(map(zam.f32_to_bits, matrix))
        m.xmtrx[:] = xm
        for i in range(128):
            m.write_floats(pos+12*i, [rng.uniform(-9, 9), rng.uniform(-14, 14), 1.0+i])
        m.run(self.entry['_span_reference'], (pos, projected, 128))
        sentinel = 0xdeadbeef
        for n in (0, 1, 2, 3, 4, 5, 16, 63, 127, 128):
            end = sq + (n//2)*32
            for ptr in range(sq-4, end+4, 4):
                m.store(ptr, sentinel)
            m.run(self.entry['_position_pairs'], (pos, sq, n))
            self.assertEqual(m.movca_addrs, list(range(sq, end, 32)))
            self.assertEqual(m.xmtrx, xm)
            self.assertEqual(m.load(sq-4), sentinel)
            self.assertEqual(m.load(end), sentinel)
            self.assertEqual([m.load(i) for i in range(sq, end, 4)],
                             [m.load(projected+i) for i in range(0, end-sq, 4)])
        for palette in (lut, 0):
            expected = []
            for i, point in enumerate((127, 0, 2, 126, 75, 50, 32, 2, 5)):
                last = 0x1000 if i in (2, 8) else 0
                uv, v, color = [rng.getrandbits(32) for _ in range(3)]
                if palette:
                    index = (i * 9981) & 65535
                    m.store(lut + index*4, color)
                    words = [point*16 | last | index << 16, uv]
                    v = sentinel
                else:
                    words = [point*16 | last << 16, uv, v, color]
                for j, word in enumerate(words):
                    m.store(src + (i*len(words)+j)*4, word)
                xyz = [m.load(projected + point*16 + j*4) for j in range(3)]
                expected += [0xe0000000 | last << 16, *xyz, uv, v, color, sentinel]
            linear = pos + 4096
            for i, point in enumerate((127, 0, 2, 126, 75, 50, 32, 2, 5)):
                for j in (0, 4, 8):
                    m.store(linear + i*12+j, m.load(pos + point*12+j))
            for name, base in (('_screen_span', projected), ('_direct_span', pos),
                               ('_linear_span', linear)):
                for n in (0, 1, 2, 3, 6, 9):
                    end = sq + n*32
                    for addr in range(sq-4, end+4, 4):
                        m.store(addr, sentinel)
                    result = m.run(self.entry[name], (sq, base, src, n), stacked=(palette,))
                    self.assertEqual(result, end)
                    self.assertEqual(m.xmtrx, xm)
                    self.assertEqual([m.load(a) for a in range(sq-4, end+4, 4)],
                                     [sentinel, *expected[:8*n], sentinel])

    def test_paired_projection_and_odd_tail(self):
        m = self.m
        rng = random.Random(13)
        view, src, ref = 0x8c100000, 0x8c100040, 0x8c110000
        m.write_floats(view, [421.5, -326.0, 320.0, 240.0])
        points = [[-2.0, 1.0, z] for z in (0, 0, 1, .5, -6, 1.5, 0)]
        points.extend([rng.uniform(-4, 4) for _ in range(3)] for _ in range(58))
        m.write_floats(src, [x for point in points for x in point])
        for count in (0, 1, 2, 3, 6, 7, 16, 65):
            matrix = zam.mat_identity() if count <= 7 else [rng.uniform(-2, 2) for _ in range(16)]
            xm = [zam.f32_to_bits(x) for x in matrix]
            m.xmtrx[:] = xm
            clipped = m.run(self.entry['_unlit_reference'], (view, src, ref, count))
            for dest in (0x8c120000, 0x8c120004, 0x8c120010, 0xac130000, 0x7c001000):
                with self.subTest(count=count, dest=hex(dest)):
                    end = dest + 16 * count
                    for ptr in range(dest-4, end+4, 4):
                        m.store(ptr, 0xdeadbeef)
                    self.assertEqual(m.run(self.entry['_unlit'], (view, src, dest, count)), clipped)
                    self.assertEqual(m.xmtrx, xm)
                    lines = [dest + i*32 for i in range(count//2)] if dest == 0x8c120000 else []
                    self.assertEqual(m.movca_addrs, lines)
                    self.assertEqual(m.load(dest-4), 0xdeadbeef)
                    self.assertEqual(m.load(end), 0xdeadbeef)
                    actual = [m.load(dest + 4*k) for k in range(count*4)]
                    self.assertEqual(actual, [m.load(ref + 4*k) for k in range(count*4)])

    def test_signed_lengths_and_halfword_uvs(self):
        m = self.m
        src, points, sq = 0x8c100002, 0x8c110000, 0x0c220000
        data, expected = [], []
        rng = random.Random(72)
        for length in (3, -3, -12, 9, 2):
            data.append(length)
            if abs(length) < 3:
                break
            for k in range(abs(length)):
                point = rng.randint(0, 65535)
                u, v = rng.randint(-32768, 32767), rng.randint(-32768, 32767)
                data.extend((point, u, v))
                x, y, z, intensity = (point + .125, -point * .5, .0625, point % 9 / 4.)
                m.write_floats(points + 16*point, [x, y, z, intensity])
                expected.append(0xf0000000 if k+1 == abs(length) else 0xe0000000)
                expected.extend(map(zam.f32_to_bits, (x, y, z, u/1024, v/1024,
                                                       intensity, intensity - 1)))
        for i, word in enumerate(data):
            m.store_sized(src + 2*i, word & 0xffff, 2)
        end = sq + 4*len(expected)
        m.store(end, 0xdeadbeef)
        self.assertEqual(m.run(self.entry['_strips'], (sq, points, src, 5)), end)
        self.assertEqual(m.load(end), 0xdeadbeef)
        self.assertEqual([m.load(a) for a in range(sq, end, 4)], expected)

    def test_lit_restarts_and_reversed_winding(self):
        m = self.m
        rng = random.Random(882)
        points, src = 0x8c100000, 0x8c400002
        indices = [0, 1, 2, 3, 34567, 65535, 60000, 7]
        for case in range(80):
            for j, index in enumerate(indices):
                p = points + 32*index
                intensity = rng.choice((-1., 0., 0.5, 2.)) if case >= 4 else (j + case) % 2
                if case >= 25:
                    intensity = rng.uniform(-2., 2.) if case >= 32 else ((case >> (j % 3)) & 1) - .5
                m.store(p, int(intensity > 0))
                ordered = case < 4 or 25 <= case < 32
                x, y = (float(j//2), float(j%2)) if ordered else (rng.uniform(-10, 10),
                                                                   rng.uniform(-10, 10))
                z = rng.uniform(1.001, 512.) if case >= 25 else 8.
                m.write_floats(p+4, [x, y, 1/z, intensity, x*z/64, y*z/64, z])
            data = []
            lengths = [8, -8, 4, -3, 2]
            for n in lengths:
                data.append(n)
                for j in range(abs(n)):
                    data += [indices[j] if ordered else rng.choice(indices),
                             rng.randint(-32768, 32767), rng.randint(-32768, 32767)]
            for i, word in enumerate(data):
                m.store_sized(src + 2*i, word & 0xffff, 2)
            outputs = []
            n = len(lengths) if case else 0
            unit = (zam.f32_to_bits(1/(256 if case & 1 else 1024)),)
            for key in ('_lit_strips_reference', '_lit_strips'):
                sq = 0x0c220000 + 32*(case & 1)
                for ptr in range(sq-4, sq+32*5*15+4, 4):
                    m.store(ptr, 0xdeadbeef)
                end = m.run(self.entry[key], (sq, points, src, n), unit)
                self.assertTrue(sq <= end <= sq+32*5*15)
                self.assertEqual(m.load(sq-4), 0xdeadbeef)
                self.assertEqual(m.load(end), 0xdeadbeef)
                outputs.append([m.load(p) for p in range(sq, end, 4)])
            self.assertEqual(outputs[0], outputs[1], case)

    def test_outline_restarts_and_reversed_winding(self):
        m = self.m
        src, points, sq = 0x8c100000, 0x8c110000, 0x0c120000
        for i, word in enumerate((5, 0, 1, 2, 0, 1, -3, 2, 1, 0, 3, 2, 1, 0, 2, 0, 1)):
            m.store_sized(src + 2*i, word & 0xffff, 2)
        xyz = [(0., 0., .25), (0., 1., .5), (1., 0., .75)]
        for i, point in enumerate(xyz):
            m.write_floats(points + 32*i + 4, point)
        expected = []
        for i, point in enumerate((0, 1, 2, 2, 0, 1, 2, 1, 0)):
            expected.append(0xf0000000 if i % 3 == 2 else 0xe0000000)
            expected.extend(map(zam.f32_to_bits, xyz[point]))
            expected.extend((0xdeadbeef, 0xdeadbeef, 0xff010203, 0xdeadbeef))
        for ptr in range(sq, sq+32*9+4, 4):
            m.store(ptr, 0xdeadbeef)
        self.assertEqual(m.run(self.entry['_outline'], (sq, points, src, 4)), sq+32*9)
        self.assertEqual([m.load(a) for a in range(sq, sq+32*9+4, 4)], expected + [0xdeadbeef])

    def test_outline_on_machine_matches_scalar_packets(self):
        m = self.m
        src, points, sq = 0x8c400002, 0x8c100000, 0x0c500000
        rng = random.Random(879)
        ids = [0, 1, 65535, 32768, 32767, 8, 2, 7]
        for trial in range(96):
            textured = trial >= 48
            sq = 0x0c500000 + 32 * (trial & 1)
            for j, index in enumerate(ids):
                x, y = ((float(j//2), float(j % 2)) if trial < 3 else
                        (rng.uniform(-200, 800), rng.uniform(-200, 600)))
                m.write_floats(points + 32*index + 4, (x, y, rng.random()))
            words = []
            lengths = [8, -8, 3, -3, 2]
            for length in lengths:
                words.append(length)
                for j in range(abs(length)):
                    words.append(ids[j] if trial < 3 else rng.choice(ids))
                    if textured:
                        words.extend((rng.randint(-32768, 32767), rng.randint(-32768, 32767)))
            for i, word in enumerate(words):
                m.store_sized(src + 2*i, word & 0xffff, 2)
            packets = []
            kind = 'unlit_uv' if textured else 'outline'
            unit = (zam.f32_to_bits(1/(256 if trial & 1 else 1024)),)
            for fn in ('_' + kind, '_reference_' + kind):
                for addr in range(sq - 4, sq + 42*32 + 4, 4):
                    m.store(addr, 0xdeadbeef)
                end = m.run(self.entry[fn], (sq, points, src, len(lengths) if trial % 48 else 0),
                            unit)
                self.assertTrue(sq <= end <= sq + 42*32)
                self.assertEqual(m.load(end), 0xdeadbeef)
                self.assertEqual(m.load(sq - 4), 0xdeadbeef)
                packets.append([m.load(addr) for addr in range(sq, end, 4)])
            self.assertEqual(*packets, trial)

    def test_cel_boundary_packet_and_saved_edge(self):
        m = self.m
        view, points, edge = 0x8c100000, 0x8c110000, 0x8c120000
        ref, dest, sq = 0x8c130000, 0x8c130040, 0x0c220000
        rng = random.Random(321)
        m.write_floats(view, [326.75, -314.625, 320., 240.])
        for n in range(40):
            for i in range(2):
                p = points + 32*i
                m.store(edge + 12*i, p)
                m.write_floats(edge + 12*i+4, [rng.uniform(-3, 3) for _ in range(2)])
                intensity = rng.uniform(.01, 4) if (n ^ i) & 1 else -rng.uniform(0, 4)
                if n < 2 and intensity <= 0:
                    intensity = 0.
                m.write_floats(p + 16, [intensity, rng.uniform(-100, 100),
                                          rng.uniform(-100, 100), rng.uniform(1, 500)])
            m.run(self.entry['_cut_reference'], (view, edge, ref))
            expected = [m.load(ref + k*4) for k in range(5)]
            for cache in (0, dest):
                for addr in (sq, dest):
                    for k in range(-1, 9):
                        m.store(addr + 4*k, 0xdeadbeef)
                end = m.run(self.entry['_cut'], (sq, view, edge, cache))
                self.assertEqual(end, sq+32)
                self.assertEqual([m.load(sq + 4*k) for k in range(-1, 9)],
                                 [0xdeadbeef, 0xe0000000, *expected,
                                  0xff102030, 0xdeadbeef, 0xdeadbeef])
                self.assertEqual([m.load(dest + 4*k) for k in range(-1, 6)],
                                 [0xdeadbeef, *(expected if cache else [0xdeadbeef]*5), 0xdeadbeef])

    def test_split_faces(self):
        m = self.m
        view, points, tri = 0x8c100000, 0x8c110000, 0x8c120000
        ref, prior, save, sq = 0x8c130000, 0x8c130040, 0x8c130080, 0x0c220000
        rng = random.Random(4)
        m.write_floats(view, [421.5, -326., 320., 240.])
        # Corner names include the direction of interpolation. Test both
        # sides of every boundary with or without the previous strip edge.
        plans = ('', 'C CA BC A B', 'B BC AB C A', 'B C AB CA A',
                 'A CA AB C B', 'A C AB BC B', 'B A BC CA C')
        sentinel = 0xdeadbeef
        for mask, plan in enumerate(plans[1:], 1):
            for case in range(5):
                expected = {}
                for i, key in enumerate('ABC'):
                    lit = (mask >> (2-i)) & 1
                    p = points + i*32
                    m.store(p, lit)
                    intensity = rng.uniform(.001, 3) if lit else (-rng.uniform(0, 2) if case else 0)
                    m.write_floats(p+4, [rng.uniform(-100, 100) for _ in range(3)] +
                                   [intensity, rng.uniform(-10, 10), rng.uniform(-10, 10),
                                    rng.uniform(1, 500)])
                    m.store(tri+i*12, p)
                    m.write_floats(tri+i*12+4, [rng.uniform(-4, 4), rng.uniform(-4, 4)])
                    expected[key] = [m.load(p+x) for x in (4, 8, 12)]
                    expected[key] += [m.load(tri+i*12+x) for x in (4, 8)]
                for i in range(3):
                    m.store(tri+36+4*i, m.load(tri+4*i))
                for i, name in enumerate(('AB', 'BC', 'CA')):
                    if name in plan:
                        m.run(self.entry['_cut_reference'], (view, tri+12*i, ref))
                        expected[name] = [m.load(ref+j*4) for j in range(5)]
                for incoming in (0, prior):
                    for out in (0, save):
                        for p in range(sq-4, sq+164, 4):
                            m.store(p, sentinel)
                        for p in range(save-4, save+24, 4):
                            m.store(p, sentinel)
                        m.write_floats(prior, [100., 200., .5, .25, .75])
                        if incoming:
                            expected['AB'] = [m.load(prior+j*4) for j in range(5)]
                        wanted = [sentinel]
                        for j, name in enumerate(plan.split()):
                            wanted += [0xe0000000 if j < 4 else 0xf0000000]
                            bright = len(name) == 2 or mask & (4 >> 'ABC'.index(name))
                            wanted += [*expected[name], 0xffabcdef if bright else 0xff123456, sentinel]
                        wanted.append(sentinel)
                        end = m.run(self.entry['_face'], (sq, view, tri, incoming), stacked=(out,))
                        self.assertEqual(end, sq + 160)
                        self.assertEqual([m.load(p) for p in range(sq-4, sq+164, 4)], wanted)
                        bc = expected['BC'] if out and 'BC' in plan else [sentinel]*5
                        self.assertEqual([m.load(p) for p in range(save-4, save+24, 4)],
                                         [sentinel, *bc, sentinel])

    def test_zero_depth_invalidates_lit_output(self):
        m = self.m
        m.xmtrx[:] = list(map(zam.f32_to_bits, zam.mat_identity()))
        m.write_floats(0x8c100000, [320., -320., 320., 240.])
        m.write_floats(0x8c100040, [0., 1., 2., 0., 1., 0., 1., 3., 0., 1., 1., 1.])
        self.assertEqual(m.run(self.entry['_lit'],
                               (0x8c100000, 0x8c100040, 0x8c120000, 2)), 0xffffffff)


if __name__ == '__main__':
    unittest.main()
