/* Ninja chunk mesh renderers (Toon, Easy, Simple, Normal) over Shine SQs. */
#if defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST)
#include "ninja_pvr.h"
#include "crowd.h"
#include "traffic.h"
#include "system/vertex_buffer.h"
#include <shine/geometry.h>
#include <shine/pvr/cel.h>
#include <shine/pvr/lit.h>

#include <dc/render.h>
#include <ninja_zam.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_quat.h>
#include <sh4zam/shz_scalar.h>
#include <shine/pvr/packet.h>
#include <shine/pvr/receiver.h>
#include <shine/transfer.h>

/* P1 cache-allocated vertex scratchpad when SHINE_OCRAM is disabled. */
#ifndef SHINE_OCRAM
_Alignas(32) ShineWorkspace shine_ocram_work;
#endif

/* -------------------------------------------------------------------------
 * Chunk Format Constants & Types
 * ------------------------------------------------------------------------- */
#define CNK_TINYOFF 8
#define CNK_MATOFF 16
#define CNK_VERTOFF 32
#define CNK_STRIPOFF 64

#define CNK_CB_BA 1
#define CNK_CB_DA 2
#define CNK_CB_EXP 3
#define CNK_CB_CP 4
#define CNK_CB_DP 5

#define CNK_CV_SH 32
#define CNK_CV_VN_SH 33
#define CNK_CV 34
#define CNK_CV_D8 35
#define CNK_CV_UF 36
#define CNK_CV_NF 37
#define CNK_CV_S5 38
#define CNK_CV_S4 39
#define CNK_CV_IN 40
#define CNK_CV_VN 41
#define CNK_CV_VN_D8 42
#define CNK_CV_VN_UF 43
#define CNK_CV_VN_NF 44
#define CNK_CV_VN_S5 45
#define CNK_CV_VN_S4 46
#define CNK_CV_VN_IN 47
#define CNK_CV_VNX 48
#define CNK_CV_VNX_D8 49
#define CNK_CV_VNX_UF 50

#define CNK_CS 64
#define CNK_CS_UVN 65
#define CNK_CS_UVH 66
#define CNK_CS_VN 67
#define CNK_CS_UVN_VN 68
#define CNK_CS_UVH_VN 69
#define CNK_CS_D8 70
#define CNK_CS_UVN_D8 71
#define CNK_CS_UVH_D8 72
#define CNK_CE 255

#define STRIP_IGNORE_LIGHT 0x01
#define STRIP_IGNORE_SPECULAR 0x02
#define STRIP_IGNORE_AMBIENT 0x04
#define STRIP_USE_ALPHA 0x08
#define STRIP_DOUBLE_SIDED 0x10
#define STRIP_FLAT_SHADE 0x20
#define STRIP_ENV_MAP 0x40

#define VCHUNK_CONTINUED 0x8000
#define VCHUNK_PASS_BITS 0x7f00
#define VCHUNK_LAST_PASS 0x0200

#define CTRL3D_CNK_CONSTANT_ATTR 0x0800U
#define CTRL3D_TRANS_MODIFIER 0x2000U
#define CTRL3D_CNK_BLEND_MODE 0x8000U
#define EVAL_UNIT_TRANSFORM                                                    \
    (NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL)

#define COLOR_BYTE_SCALE 0.00392157F
#define BUMP_AXIS_UNIT 32767.0F
#define VNX_UNIT_SCALE 0.000030517578F

typedef struct {
    Sint32 *vlist;
    Sint16 *plist;
    NJS_POINT3 center;
    Float r;
} CnkModel;

typedef struct CnkObject {
    Uint32 evalflags;
    CnkModel *model;
    Float pos[3];
    Angle ang[3];
    Float scl[3];
    struct CnkObject *child;
    struct CnkObject *sibling;
} CnkObject;

/* Exact vertex buffer layouts expected by 2-pass `src/motion/depth_mesh.c`
 * and `src/motion/offset_mesh.c` when projecting into `_nj_vertex_buf_`. */
typedef struct {
    Float x, y, ooz;
    union {
        Float intensity;
        Uint32 color;
    };
} EasyVertex;

typedef ShineGlossPoint SimpleVertex;
typedef ShineCelPoint ToonVertex;
_Static_assert(sizeof(ToonVertex) == 32, "one cache line per cel vertex");

typedef struct {
    Sint32 clip;
    Float sx, sy, ooz;
    NJS_POINT3 p;
    Uint32 dmy1;
    Sint32 vtype;
    NJS_VECTOR v;
    union {
        Uint32 argb[2];
        Float inten[2];
    } col;
    Sint32 ninja_flag, user_flag;
} NormalVertex;

_Static_assert(sizeof(EasyVertex) == 16, "EasyVertex ABI size");
_Static_assert(sizeof(SimpleVertex) == 32, "SimpleVertex ABI size");
_Static_assert(sizeof(ToonVertex) == 32, "ToonVertex ABI size");
_Static_assert(sizeof(NormalVertex) == 64, "NormalVertex ABI size");

static Int s_cnk_clip_num = 0;
static Int s_cnk_clip_vtx = 0;
static Sint16 *s_plist_cache[256];

/* Per-model screen-bounds state for zero-P2-read TRANS_MOD receiver tracking.
 */
static struct {
    const float *xy_first;
    uint32_t count;
    uint32_t byte_stride;
    bool valid;
    bool covered;
} s_cnk_tm;

static inline void prepare_cnk_tm_model(const void *xy_first, uint32_t count,
                                        uint32_t byte_stride, bool unclipped)
{
    s_cnk_tm.xy_first = (const float *)xy_first;
    s_cnk_tm.count = count;
    s_cnk_tm.byte_stride = byte_stride;
    s_cnk_tm.valid = unclipped && xy_first != NULL && count > 0U;
    s_cnk_tm.covered = false;
}

static __attribute__((noinline)) void cover_current_cnk_tm_model(void)
{
    if (s_cnk_tm.covered || !ninja_tm_tracking_needed()) {
        s_cnk_tm.covered = true;
        return;
    }
    s_cnk_tm.covered = true;
    if (!s_cnk_tm.valid) {
        ninja_mark_tm_all_tiles();
        return;
    }
    const uint8_t *p = (const uint8_t *)s_cnk_tm.xy_first;
    float first_xy[2];
    __builtin_memcpy(first_xy, p, sizeof(first_xy));
    if (!shine_pvr_tile_coordinate(first_xy[0]) ||
        !shine_pvr_tile_coordinate(first_xy[1])) {
        ninja_mark_tm_all_tiles();
        return;
    }
    float left = first_xy[0], right = first_xy[0];
    float top = first_xy[1], bottom = first_xy[1];
    uint32_t stride = s_cnk_tm.byte_stride;
    for (uint32_t i = 1U; i < s_cnk_tm.count; ++i) {
        p += stride;
        float xy[2];
        __builtin_memcpy(xy, p, sizeof(xy));
        if (!shine_pvr_tile_coordinate(xy[0]) ||
            !shine_pvr_tile_coordinate(xy[1])) {
            ninja_mark_tm_all_tiles();
            return;
        }
        if (xy[0] < left) {
            left = xy[0];
        } else if (xy[0] > right) {
            right = xy[0];
        }
        if (xy[1] < top) {
            top = xy[1];
        } else if (xy[1] > bottom) {
            bottom = xy[1];
        }
    }
    ninja_cover_tm_screen_rect(left, top, right, bottom);
}

/* -------------------------------------------------------------------------
 * Shared Helpers: OCRAM Check, Color Packing, Material/Texture/Header State
 * ------------------------------------------------------------------------- */

static inline uint32_t cnk_vkind_words(uint32_t kind)
{
    switch (kind) {
    case CNK_CV:
        return 3U;
    case CNK_CV_SH:
    case CNK_CV_D8:
    case CNK_CV_UF:
    case CNK_CV_NF:
    case CNK_CV_S5:
    case CNK_CV_S4:
    case CNK_CV_IN:
        return 4U;
    case CNK_CV_VNX:
        return 5U;
    case CNK_CV_VN:
    case CNK_CV_VNX_D8:
    case CNK_CV_VNX_UF:
        return 6U;
    case CNK_CV_VN_D8:
    case CNK_CV_VN_UF:
    case CNK_CV_VN_NF:
    case CNK_CV_VN_S5:
    case CNK_CV_VN_S4:
    case CNK_CV_VN_IN:
        return 7U;
    case CNK_CV_VN_SH:
        return 8U;
    default:
        return 0U;
    }
}

static inline uint32_t cnk_vbuf_capacity(size_t elem_size)
{
    if (!_nj_vertex_buf_ || _nj_vertex_num_ <= 0) {
        return 0U;
    }
    return (uint32_t)(((size_t)_nj_vertex_num_ * NINJA_SLOT_BYTES) / elem_size);
}

static inline uint32_t cnk_single_vlist_count(const CnkModel *model)
{
    if (!model || !model->vlist || !model->plist) {
        return 0U;
    }
    const uint32_t *v = (const uint32_t *)model->vlist;
    uint32_t w0 = v[0];
    uint32_t head = w0 & 0xffffU;
    if (head == CNK_CE || (head & VCHUNK_CONTINUED)) {
        return 0U;
    }
    uint32_t stride = cnk_vkind_words(head & 0xffU);
    if (stride == 0U) {
        return 0U;
    }
    uint32_t words = w0 >> 16;
    uint32_t w1 = v[1];
    uint32_t offset = w1 & 0xffffU;
    uint32_t count = w1 >> 16;
    if (offset != 0U || count == 0U || words != 1U + count * stride) {
        return 0U;
    }
    return (((uint32_t)v[1U + words] & 0xffffU) == CNK_CE) ? count : 0U;
}

static inline uint32_t f2u_bits(float f)
{
    union {
        float f;
        uint32_t u;
    } u = {f};
    return u.u;
}

static inline float u2f_bits(uint32_t w)
{
    union {
        uint32_t u;
        float f;
    } u = {w};
    return u.f;
}

static inline bool cnk_p1_cache_aligned(const void *p)
{
#ifdef __sh__
    return ((uintptr_t)p & 0xe000001fU) == 0x80000000U;
#else
    (void)p;
    return false;
#endif
}

static inline float clamp01(float x)
{
    return shz_saturatef(x);
}

Uint32 njRgbPack(NJS_ARGB *color)
{
    uint32_t a = (uint32_t)(Int)(clamp01(color->a) * 255.0F);
    uint32_t r = (uint32_t)(Int)(clamp01(color->r) * 255.0F);
    uint32_t g = (uint32_t)(Int)(clamp01(color->g) * 255.0F);
    uint32_t b = (uint32_t)(Int)(clamp01(color->b) * 255.0F);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

static inline uint32_t interpolate_argb(uint32_t c0, uint32_t c1, float t)
{
    uint32_t f = (uint32_t)(clamp01(t) * 256.0F);
    uint32_t inv = 256U - f;
    uint32_t rb = (((c0 & 0x00ff00ffU) * inv + (c1 & 0x00ff00ffU) * f) >> 8) &
                  0x00ff00ffU;
    uint32_t ag =
        (((c0 >> 8) & 0x00ff00ffU) * inv + ((c1 >> 8) & 0x00ff00ffU) * f) &
        0xff00ff00U;
    return ag | rb;
}

static inline uint32_t fade_argb_alpha(uint32_t argb, float alpha_scale)
{
    uint32_t a =
        (uint32_t)((float)((argb >> 24) & 0xffU) * clamp01(alpha_scale));
    return (argb & 0x00ffffffU) | (a << 24);
}

static inline uint32_t modulate_argb_float(uint32_t argb, float inten,
                                           float alpha_scale)
{
    float s = clamp01(inten);
    uint32_t a =
        (uint32_t)((float)((argb >> 24) & 0xffU) * clamp01(alpha_scale));
    uint32_t r = (uint32_t)((float)((argb >> 16) & 0xffU) * s);
    uint32_t g = (uint32_t)((float)((argb >> 8) & 0xffU) * s);
    uint32_t b = (uint32_t)((float)(argb & 0xffU) * s);
    return (a << 24) | (r << 16) | (g << 8) | b;
}

void njSetkmCnkBlendMode(Uint32 attr)
{
    uint32_t src_attr = (_nj_control_3d_flag_ & CTRL3D_CNK_BLEND_MODE)
                            ? _nj_cnk_blend_mode_
                            : attr;
    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER &
                   ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK);
    tsp |= (src_attr << 18) & (PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK);
    _nj_current_ctx_->TSPPARAMBUFFER = tsp;
}

static Sint32 bind_cnk_texture(uint32_t idx, uint32_t sampling)
{
    if (!_nj_current_texlist || !_nj_current_texlist->textures) {
        return 0;
    }
    if (idx >= _nj_current_texlist->nbTexture) {
        return 0;
    }
    NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[idx].texaddr);
    if (!tex) {
        return 0;
    }

    KMVERTEXCONTEXT *ctx = _nj_current_ctx_;
    uint32_t tsp = ctx->TSPPARAMBUFFER;
    uint32_t uv = tex->tspparambuffer & PVR_TSP_UV_MASK;
    /* Always take the live handle. A texture can move or change format
     * without changing its global index, bank or texture size. */
    _nj_current_texture = tex->globalIndex;
    _nj_current_texture_bank = tex->bank;
    ctx->TexturePARAMBUFFER = tex->texparambuffer;
    _nj_texglobal_color_ = (tex->texinfo.texsurface.Type >> 8) & 0xff00U;
    const uint32_t fields = PVR_TSP_FLIP_MASK | PVR_TSP_CLAMP_MASK |
                            PVR_TSP_FILTER_MASK | PVR_TSP_SUPERSAMPLE |
                            PVR_TSP_MIPMAP_D_MASK | PVR_TSP_UV_MASK;
    ctx->TSPPARAMBUFFER = (tsp & ~fields) | sampling | uv;
    return (Sint32)_nj_texglobal_color_;
}

Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n)
{
    const uint32_t clamp_flip = (PVR_TSP_FLIP_MASK | PVR_TSP_CLAMP_MASK) >> 3;
    uint32_t sampling = ((attr & clamp_flip) << 3) |
                        (attr & PVR_TSP_MIPMAP_D_MASK) | ((n & 0x6000U) >> 1);
    return bind_cnk_texture(n & 0x1fffU, sampling);
}

/* Keep the uncommon RGB conversion out of the diffuse-only path. An
 * achromatic specular can carry a different exponent in its top byte. */
static __attribute__((noinline)) void unpack_argb_floats(Float *dst, uint32_t c)
{
    dst[0] = (Float)(c >> 24) * COLOR_BYTE_SCALE;
    uint32_t rgb = c & 0x00ffffffU;
    if (rgb == 0 || rgb == 0x00ffffffU) {
        dst[1] = dst[2] = dst[3] = rgb ? 255.0F * COLOR_BYTE_SCALE : 0.0F;
    } else {
        dst[1] = (Float)((c >> 16) & 255U) * COLOR_BYTE_SCALE;
        dst[2] = (Float)((c >> 8) & 255U) * COLOR_BYTE_SCALE;
        dst[3] = (Float)(c & 255U) * COLOR_BYTE_SCALE;
    }
}

static inline uint32_t read_mat_u32(const Uint16 **words)
{
    const Uint16 *w = *words;
    *words = w + 2;
    return (uint32_t)w[0] | ((uint32_t)w[1] << 16);
}

void njCnkSetMaterial(Uint32 attr, Uint32 *data, NJS_ARGB *diffuse,
                      NJS_ARGB *ambient, NJS_ARGB *specular)
{
    const Uint16 *words = (const Uint16 *)data;
    uint32_t presence = attr & 7U;
    if (presence & 1U) {
        uint32_t c = read_mat_u32(&words);
        if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CONSTANT_MATERIAL) {
            if (diffuse) {
                *diffuse = _nj_constant_material_;
            }
        } else if (diffuse) {
            Float *d = (Float *)diffuse;
            if (c == 0xffffffffU) {
                /* The rounded byte scale puts white slightly above one. */
                d[0] = d[1] = d[2] = d[3] = 255.0F * COLOR_BYTE_SCALE;
            } else {
                unpack_argb_floats(d, c);
            }
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_OFFSET_MATERIAL) {
                d[0] += _nj_constant_material_.a;
                d[1] += _nj_constant_material_.r;
                d[2] += _nj_constant_material_.g;
                d[3] += _nj_constant_material_.b;
            }
        }
    }
    if (presence & 2U) {
        uint32_t c = read_mat_u32(&words);
        if (ambient) {
            unpack_argb_floats((Float *)ambient, c);
        }
    }
    if (presence & 4U) {
        uint32_t c = read_mat_u32(&words);
        if (specular) {
            unpack_argb_floats((Float *)specular, c);
        }
    }
    njSetkmCnkBlendMode(attr);
}

/* Signed excess is measured in view space. Pull the plane normal back
 * through the linear part of the model matrix. Its length scales the
 * sphere's support radius, including nonuniform scale and shear. */
static inline bool sphere_outside(float excess, shz_vec3_t normal, float r2)
{
    if (excess <= 0.0F) {
        return false;
    }
    shz_vec3_t local = shz_xmtrx_transform_vec3_transpose(normal);
    return excess * excess > r2 * shz_vec3_magnitude_sqr(local);
}

Int njCnkModelClip(CnkModel *model)
{
    shz_vec3_t pos = shz_xmtrx_transform_point3(
        shz_vec3_init(model->center.x, model->center.y, model->center.z));
    float r2 = model->r * model->r;
    shz_vec3_t z = shz_vec3_init(0, 0, 1);
    if (sphere_outside(pos.z - _nj_far_clip_, z, r2) ||
        sphere_outside(_nj_near_clip_ - pos.z, z, r2)) {
        return 1;
    }
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float right = _nj_2d_clip_[1].x - _nj_screen_.cx;
    float left = _nj_2d_clip_[0].x - _nj_screen_.cx;
    float bottom = _nj_2d_clip_[1].y - _nj_screen_.cy;
    float top = _nj_2d_clip_[0].y - _nj_screen_.cy;
    return sphere_outside(pos.x * sx - right * pos.z,
                          shz_vec3_init(sx, 0, -right), r2) ||
           sphere_outside(left * pos.z - pos.x * sx,
                          shz_vec3_init(sx, 0, -left), r2) ||
           sphere_outside(pos.y * sy - bottom * pos.z,
                          shz_vec3_init(0, sy, -bottom), r2) ||
           sphere_outside(top * pos.z - pos.y * sy, shz_vec3_init(0, sy, -top),
                          r2);
}

static inline bool main_view_offscreen(float left, float top, float right,
                                       float bottom)
{
    return _nj_screen_.w == 640.0F && _nj_screen_.h == 480.0F &&
           left > -32000.0F && top > -32000.0F && right < 32000.0F &&
           bottom < 32000.0F &&
           (left > 642.0F || right < -2.0F || top > 482.0F || bottom < -2.0F);
}

static inline uint32_t *cnk_sq_reserve(ShineSqStream *stream, uint32_t *sq,
                                       uint32_t packets)
{
    (void)packets;
#ifdef __sh__
    if (stream->direct_ta) {
        sq = (uint32_t *)(SHINE_SQ_APERTURE | ((uintptr_t)sq & 0x0000ffe0U));
    }
#else
    (void)stream;
#endif
    return (uint32_t *)__builtin_assume_aligned(sq, 32);
}

static inline void cnk_sq_finish(ShineSqStream *stream, uint32_t *sq)
{
    stream->sq = sq;
}

typedef enum { CNK_COLOR_PACKED = 0U, CNK_COLOR_INTENSITY = 2U } CnkColorFmt;

typedef struct {
    bool trans;
    bool textured;
    bool gouraud;
    bool offset;
    CnkColorFmt color_fmt;
    const Float *face_color;
    const Float *offset_color;
} CnkPolyHeaderCfg;

/* The format and the presence of offset and face colors are constants at
 * each call site. Fold them into the header template at compile time. */
static inline __attribute__((always_inline)) void
build_cnk_poly_words(const CnkPolyHeaderCfg *cfg, ShineHwList actual_list,
                     uint32_t out_words[4])
{
    uint32_t pcw =
        (_nj_current_ctx_->GLOBALPARAMBUFFER &
         (PVR_PCW_CLIP_MASK | PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) |
        PVR_PCW_POLYGON | ((uint32_t)actual_list << PVR_PCW_LIST_SHIFT) |
        ((uint32_t)cfg->color_fmt << PVR_PCW_COLOR_SHIFT);

    uint32_t isp = _nj_current_ctx_->ISPPARAMBUFFER &
                   (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK |
                    PVR_ISP_ZWRITE_DIS | PVR_ISP_D_EXACT);

    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    uint32_t tcw = cfg->textured ? _nj_current_ctx_->TexturePARAMBUFFER : 0U;

    if (cfg->textured) {
        pcw |= PVR_PCW_TEXTURE;
    } else {
        tsp &= ~PVR_TSP_IGNORE_ALPHA;
    }
    if (cfg->gouraud) {
        pcw |= PVR_PCW_GOURAUD;
    }
    if (cfg->offset) {
        pcw |= PVR_PCW_OFFSET;
    }
    /* The same 3-bit vertex format appears in PCW and ISP. */
    _Static_assert((PVR_PCW_TEXTURE << 22) == PVR_ISP_TEXTURE &&
                       (PVR_PCW_OFFSET << 22) == PVR_ISP_OFFSET &&
                       (PVR_PCW_GOURAUD << 22) == PVR_ISP_GOURAUD,
                   "PVR polygon format");
    isp |= (pcw & (PVR_PCW_TEXTURE | PVR_PCW_OFFSET | PVR_PCW_GOURAUD)) << 22;
    if (cfg->trans) {
        tsp |= PVR_TSP_ALPHA;
    } else {
        /* Opaque polygons override blend factors to ONE/ZERO and clear
         * TSP_ALPHA. */
        tsp &= ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_ALPHA);
        tsp |= (1U << PVR_TSP_SRC_SHIFT);
    }

    if (_nj_control_3d_flag_ &
        (NJD_CONTROL_3D_SHADOW | CTRL3D_TRANS_MODIFIER)) {
        pcw |= PVR_PCW_SHADOW;
        if (!ninja_cheap_shadow_enabled()) {
            pcw |= PVR_PCW_VOLUMES;
        }
    }

    out_words[0] = pcw;
    out_words[1] = isp;
    out_words[2] = tsp;
    out_words[3] = tcw;
}

static inline __attribute__((always_inline)) uint32_t *
emit_cnk_header_words(uint32_t *sq, const uint32_t words[4],
                      const CnkPolyHeaderCfg *cfg)
{
    if (cfg->color_fmt == CNK_COLOR_INTENSITY && cfg->face_color) {
        if (cfg->offset && cfg->offset_color) {
            uint32_t *out = shine_sq_emit_header(sq, words[0], words[1],
                                                 words[2], words[3]);
            uint32_t cwords[8] = {
                f2u_bits(cfg->face_color[0]),   f2u_bits(cfg->face_color[1]),
                f2u_bits(cfg->face_color[2]),   f2u_bits(cfg->face_color[3]),
                f2u_bits(cfg->offset_color[0]), f2u_bits(cfg->offset_color[1]),
                f2u_bits(cfg->offset_color[2]), f2u_bits(cfg->offset_color[3]),
            };
            return shine_sq_emit_words(out, cwords);
        }
        const Float *c = cfg->face_color;
        return shine_sq_emit_intensity_header(sq, words[0], words[1], words[2],
                                              words[3], c[0], c[1], c[2], c[3]);
    }
    return shine_sq_emit_header(sq, words[0], words[1], words[2], words[3]);
}

static inline uint32_t *emit_pvr_vtx_packed(uint32_t *sq, uint32_t cmd, float x,
                                            float y, float ooz, float u,
                                            float v, uint32_t argb,
                                            uint32_t oargb)
{
    return shine_sq_emit_vtx_offset(sq, cmd, x, y, ooz, u, v, argb, oargb);
}

static inline uint32_t *emit_toon_vtx(uint32_t *sq, uint32_t cmd, float x,
                                      float y, float ooz, float u, float v,
                                      uint32_t argb, bool textured)
{
    return textured ? shine_sq_emit_vtx(sq, cmd, x, y, ooz, u, v, argb)
                    : shine_sq_emit_vtx_plain(sq, cmd, x, y, ooz, argb);
}

static inline uint32_t *emit_pvr_vtx_intens(uint32_t *sq, uint32_t cmd, float x,
                                            float y, float ooz, float u,
                                            float v, float base_i, float off_i)
{
    return shine_sq_emit_vtx_intens(sq, cmd, x, y, ooz, u, v, base_i, off_i);
}

/* Closed-form O(1) packet bound from chunk word count, avoiding a pre-pass
 * walk. */
static inline uint32_t max_strip_vertices(unsigned chunk_words,
                                          unsigned strips_word, unsigned stride)
{
    unsigned strips = strips_word & 0x3fffU;
    if (!strips || chunk_words <= 1U + strips) {
        return 0;
    }
    unsigned payload = chunk_words - 1U - strips;
    return stride == 3U ? (uint32_t)(((uint64_t)payload * 0x55555556ULL) >> 32)
                        : payload / stride;
}

static inline uint32_t max_strip_triangles(uint32_t max_verts)
{
    /* A later strip can be empty or short. Only the first two vertices
     * are guaranteed not to contribute a triangle. */
    return max_verts > 2U ? max_verts - 2U : 0U;
}

static inline uint32_t bound_strip_packets(uint32_t chunk_words,
                                           uint32_t strips_word,
                                           uint32_t idx_stride,
                                           uint32_t per_tri_mult,
                                           uint32_t per_vtx_mult)
{
    uint32_t max_verts =
        max_strip_vertices(chunk_words, strips_word, idx_stride);
    uint32_t max_tris = max_strip_triangles(max_verts);
    return 2U + max_verts * per_vtx_mult + max_tris * per_tri_mult;
}

/* =========================================================================
 * PART 1: TOON / CEL-SHADED CHARACTER, SKATER RECEIVER & TRAFFIC RENDERER
 * ========================================================================= */

static struct {
    Float x, y, z;
    Float intensity, ambient;
    Int count;
    const Sint16 *data;
    ToonVertex *destination;
    ShineProjection screen;
    Int flat_texture;
} s_toon_light;

static Float s_toon_lit_color[4] = {1.0F, 1.0F, 1.0F, 1.0F};
static Float s_toon_dark_color[4] = {1.0F, 1.0F, 1.0F, 1.0F};
static Float s_toon_diffuse[4] = {1.0F, 1.0F, 1.0F, 1.0F};
static Uint32 s_toon_colors[2]; /* [0] = dark, [1] = lit */

enum { TOON_COLOR_SLOTS = 8 };

typedef struct {
    Uint32 diffuse[4];
    Uint32 light, dark;
    Uint32 gen;
} ToonColorCache;

static ToonColorCache s_toon_lit_cache[TOON_COLOR_SLOTS];
static ToonColorCache s_toon_unlit_cache[TOON_COLOR_SLOTS];
static Uint32 s_toon_color_gen = 1U;
static Int s_toon_promote = 0;
static Int s_toon_shadow = 0;
static Int s_toon_shadow_ready = 0;

static struct {
    bool valid;
    ShineHwList list;
    uint32_t *cursor;
    uint32_t epoch;
    uint32_t words[4];
} s_toon_hdr_cache;

void set_chunk_light_direction(Float x, Float y, Float z)
{
    s_toon_light.x = x;
    s_toon_light.y = y;
    s_toon_light.z = z;
    s_toon_light.screen.scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    s_toon_light.screen.scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    s_toon_light.screen.cx = _nj_screen_.cx;
    s_toon_light.screen.cy = _nj_screen_.cy;
}

void set_chunk_light_intensity(Float intensity, Float ambient)
{
    s_toon_light.intensity = -intensity;
    s_toon_light.ambient = ambient;
}

static inline void bump_toon_color_gen(void)
{
    if (++s_toon_color_gen == 0U) {
        __builtin_memset(s_toon_lit_cache, 0, sizeof(s_toon_lit_cache));
        __builtin_memset(s_toon_unlit_cache, 0, sizeof(s_toon_unlit_cache));
        s_toon_color_gen = 1U;
    }
}

void set_chunk_light_colors(Uint32 lit_argb, Uint32 dark_argb)
{
    bump_toon_color_gen();
    s_toon_lit_color[3] = (Float)(lit_argb & 0xffU) / 255.0F;
    s_toon_lit_color[2] = (Float)((lit_argb >> 8) & 0xffU) / 255.0F;
    s_toon_lit_color[1] = (Float)((lit_argb >> 16) & 0xffU) / 255.0F;
    s_toon_lit_color[0] = (Float)((lit_argb >> 24) & 0xffU) / 255.0F;

    s_toon_dark_color[3] = (Float)(dark_argb & 0xffU) / 255.0F;
    s_toon_dark_color[2] = (Float)((dark_argb >> 8) & 0xffU) / 255.0F;
    s_toon_dark_color[1] = (Float)((dark_argb >> 16) & 0xffU) / 255.0F;
    s_toon_dark_color[0] = (Float)((dark_argb >> 24) & 0xffU) / 255.0F;
}

static void pack_toon_strip_colors(Int unlit)
{
#if SHINE_SCENERY
    if (!s_toon_shadow_ready) {
        Int next = toon_shadowed();
        s_toon_shadow_ready = 1;
        if (next != s_toon_shadow) {
            s_toon_shadow = next;
            bump_toon_color_gen();
        }
    }
#endif
    uint32_t ch[4];
    __builtin_memcpy(ch, s_toon_diffuse, sizeof(ch));
    uint32_t slot =
        ((ch[1] >> 15) ^ (ch[2] >> 17) ^ (ch[3] >> 19) ^ (ch[0] >> 21)) &
        (TOON_COLOR_SLOTS - 1U);
    ToonColorCache *entry =
        unlit ? &s_toon_unlit_cache[slot] : &s_toon_lit_cache[slot];
    if (entry->gen == s_toon_color_gen && entry->diffuse[0] == ch[0] &&
        entry->diffuse[1] == ch[1] && entry->diffuse[2] == ch[2] &&
        entry->diffuse[3] == ch[3]) {
        s_toon_colors[1] = entry->light;
        if (!unlit) {
            s_toon_colors[0] = entry->dark;
        }
        return;
    }
    entry->gen = s_toon_color_gen;
    entry->diffuse[0] = ch[0];
    entry->diffuse[1] = ch[1];
    entry->diffuse[2] = ch[2];
    entry->diffuse[3] = ch[3];

    float scale = s_toon_shadow ? 0.5F : 1.0F;
    if (unlit) {
        NJS_ARGB c = {s_toon_diffuse[0], s_toon_diffuse[1] * scale,
                      s_toon_diffuse[2] * scale, s_toon_diffuse[3] * scale};
        s_toon_colors[1] = njRgbPack(&c);
    } else {
        NJS_ARGB cl = {s_toon_diffuse[0] * s_toon_lit_color[0],
                       s_toon_diffuse[1] * s_toon_lit_color[1] * scale,
                       s_toon_diffuse[2] * s_toon_lit_color[2] * scale,
                       s_toon_diffuse[3] * s_toon_lit_color[3] * scale};
        s_toon_colors[1] = njRgbPack(&cl);
        NJS_ARGB cd = {s_toon_diffuse[0] * s_toon_dark_color[0],
                       s_toon_diffuse[1] * s_toon_dark_color[1] * scale,
                       s_toon_diffuse[2] * s_toon_dark_color[2] * scale,
                       s_toon_diffuse[3] * s_toon_dark_color[3] * scale};
        s_toon_colors[0] = njRgbPack(&cd);
        entry->dark = s_toon_colors[0];
    }
    entry->light = s_toon_colors[1];
}

/* Skater PlayerBody pre-bound receiver & outline tables. */
typedef ShineCelCorner ToonCorner;

enum { BODY_PAINTS = 16 };

/* tools/shine_skaters.py. The two roots move together with the PLAY
 * image. Validate the relative layout and the tagged program at each
 * joint before publishing either body. */
typedef struct {
    uint32_t distance;
    uint16_t first, skating, graffiti;
} SkaterPair;

typedef struct {
    uint16_t back, program, offset, count;
    uint16_t first, end, outline, batch;
    int16_t bounds[6];
    uint16_t runs, flags;
} SkaterJoint;

typedef struct {
    uint8_t count, paint;
} SkaterRun;

_Static_assert(sizeof(SkaterJoint) == 32, "one cache line per bind record");
enum { BODY_HEAD = 1, BODY_BATCH = 2, BODY_GATHER = 4, BODY_UNLIT = 16 };

#if SHINE_SCENERY && (defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST))
#include "shine_skaters.inc"
#endif

typedef struct {
    Uint32 color;
    Uint16 attr;
    Uint16 unlit;
} BodyPaint;

typedef struct {
    const Sint16 *list;
    Uint32 select;
    Uint16 count;
    Uint16 triangles;
    Uint8 paint, format;
} BodyBatch;

typedef struct {
    const Sint32 *vertices;
    const Sint16 *polygons;
    shz_vec3_t center, half;
    const Float *outline;
    Uint16 lit_first, lit_end;
    const BodyBatch *begin, *finish;
    int with_head;
} ReceiverJoint;

typedef struct {
    const struct Model *model;
    unsigned count;
    BodyPaint paints[BODY_PAINTS];
#if SKATER_PAIRS
    ReceiverJoint joints[BODY_JOINTS];
    BodyBatch batches[BODY_BATCHES];
#else
    ReceiverJoint joints[1];
#endif
} PlayerBody;

static PlayerBody s_bodies[2];
#if SKATER_PAIRS
/* The baker assigns overlapping XYZ spans only for exact matches.
 * Both poses keep their packed strip data in PLAY. */
static _Alignas(32) Float body_outline[3 * BODY_OUTLINE];
#endif

static struct {
    const PlayerBody *body;
    ToonVertex *vertices;
    Int capacity;
    unsigned next;
    int active, solid, has_bounds, fallback, emitted_tp;
    ShineReceiver bounds;
} s_receiver;

typedef struct {
    Float diffuse[4];
    Uint32 light, dark;
} BodyColorEntry;

static struct {
    BodyColorEntry colors[BODY_PAINTS];
    Uint32 ready, select, attr, attr_valid, color_gen;
    const PlayerBody *body;
} s_palette;

static inline bool plain_strips_word(int word)
{
    return word > 0 && (word & ~0x3fff) == 0;
}

/* Transform unlit & lit ToonVertex arrays through live XMTRX. */
static Int transform_toon_vertices_unlit(const Float *src, ToonVertex *dst,
                                         Int count)
{
    const float sx = s_toon_light.screen.scale_x,
                sy = s_toon_light.screen.scale_y;
    const float cx = s_toon_light.screen.cx, cy = s_toon_light.screen.cy;
    const bool alloc_lines = cnk_p1_cache_aligned(dst);
    Int clipped = 0;

    for (; count >= 2; count -= 2, src += 6, dst += 2) {
        SHZ_PREFETCH(src + 6);
        shz_vec3_t v0 = shz_xmtrx_transform_point3(shine_load3(src));
        float ooz0 = 1.0F / v0.z;
        if (alloc_lines) {
            shz_dcache_alloc_line(&dst[0]);
        }
        shz_vec3_t v1 = shz_xmtrx_transform_point3(shine_load3(src + 3));
        clipped += !(v0.z > 1.0F);
        dst[0].lit = 1;
        dst[0].intensity = 1.0F;
        dst[0].x = v0.x;
        dst[0].y = v0.y;
        dst[0].z = v0.z;
        float x0 = shz_opaquef(v0.x * sx);
        float y0 = shz_opaquef(v0.y * sy);
        float ooz1 = 1.0F / v1.z;
        if (alloc_lines) {
            shz_dcache_alloc_line(&dst[1]);
        }
        dst[0].sx = shz_fmaf(ooz0, x0, cx);
        dst[0].sy = shz_fmaf(ooz0, y0, cy);
        dst[0].ooz = ooz0;
        clipped += !(v1.z > 1.0F);
        dst[1].lit = 1;
        dst[1].intensity = 1.0F;
        dst[1].x = v1.x;
        dst[1].y = v1.y;
        dst[1].z = v1.z;
        float x1 = shz_opaquef(v1.x * sx);
        float y1 = shz_opaquef(v1.y * sy);
        dst[1].sx = shz_fmaf(ooz1, x1, cx);
        dst[1].sy = shz_fmaf(ooz1, y1, cy);
        dst[1].ooz = ooz1;
    }
    if (count > 0) {
        shz_vec3_t v0 = shz_xmtrx_transform_point3(shine_load3(src));
        float ooz0 = 1.0F / v0.z;
        if (alloc_lines) {
            shz_dcache_alloc_line(&dst[0]);
        }
        clipped += !(v0.z > 1.0F);
        dst[0].lit = 1;
        dst[0].intensity = 1.0F;
        dst[0].x = v0.x;
        dst[0].y = v0.y;
        dst[0].z = v0.z;
        dst[0].sx = shz_fmaf(ooz0, shz_opaquef(v0.x * sx), cx);
        dst[0].sy = shz_fmaf(ooz0, shz_opaquef(v0.y * sy), cy);
        dst[0].ooz = ooz0;
    }
    return clipped;
}

static Int transform_toon_vertices_lit(const Float *src, ToonVertex *dst,
                                       Int count)
{
    shz_vec3_t scaled_light =
        shz_vec3_init(s_toon_light.x * s_toon_light.intensity,
                      s_toon_light.y * s_toon_light.intensity,
                      s_toon_light.z * s_toon_light.intensity);
    shz_vec3_t ol = shz_xmtrx_transform_vec3_transpose(scaled_light);
    shz_vec4_t light = shz_vec3_vec4(ol, s_toon_light.ambient);
    return (Int)shine_project_cel(&s_toon_light.screen, light, src, dst,
                                  (unsigned)count);
}

/* Cel-shaded triangle terminator splitting & strip emitters. */
typedef ShineCelCut ToonCutPoint;

enum {
    TPT_A,
    TPT_B,
    TPT_C,
    TPT_AB,
    TPT_BC,
    TPT_CA,
    TPT_COUNT,
    TOON_ADVANCES = 5
};

typedef struct {
    const Sint16 *next;
    ToonCutPoint *window;
    ToonCutPoint points[TPT_COUNT + TOON_ADVANCES];
    ToonCorner *last_flat;
    ToonCutPoint *edge_flat;
    ToonCorner corners_flat[3 + TOON_ADVANCES];
    ToonCutPoint cuts_flat[2];
} ToonSplitState;

static inline void copy_toon_pt(ToonCutPoint *out, const ToonVertex *v,
                                float tu, float tv)
{
    out->x = v->sx;
    out->y = v->sy;
    out->ooz = v->ooz;
    out->u = tu;
    out->v = tv;
}

static __attribute__((noinline)) void
compute_toon_cut(const ToonVertex *a, float u0, float v0, const ToonVertex *b,
                 float u1, float v1, ToonCutPoint *out)
{
    float denom = a->intensity - b->intensity;
    float t = (denom != 0.0F) ? (a->intensity / denom) : 0.5F;
    float z = shz_lerpf(a->z, b->z, t);
    float ooz = (z > 1.0e-5F) ? (1.0F / z) : 1.0F;
    float x = shz_lerpf(a->x, b->x, t) * s_toon_light.screen.scale_x * ooz +
              s_toon_light.screen.cx;
    float y = shz_lerpf(a->y, b->y, t) * s_toon_light.screen.scale_y * ooz +
              s_toon_light.screen.cy;
    float u = shz_lerpf(u0, u1, t);
    float v = shz_lerpf(v0, v1, t);
    out->x = x;
    out->y = y;
    out->ooz = ooz;
    out->u = u;
    out->v = v;
}

static inline void send_toon_cut_pt(uint32_t *sq, const ToonCutPoint *p,
                                    uint32_t color, uint32_t cmd, bool textured)
{
    (void)emit_toon_vtx(sq, cmd, p->x, p->y, p->ooz, p->u, p->v, color,
                        textured);
}

static __attribute__((noinline)) uint32_t *
split_toon_triangle(const ToonVertex *a, const ToonVertex *b,
                    const ToonVertex *c, float u0, float v0, float u1, float v1,
                    float u2, float v2, uint32_t *sq, ToonSplitState *split,
                    const Sint16 *list, int stride, bool textured)
{
    typedef struct {
        Sint8 quad_lit;
        Uint8 order[7];
    } SplitParts;
    static const SplitParts parts[8] = {
        [1] = {0, {TPT_CA, TPT_A, TPT_AB, TPT_CA, TPT_AB, TPT_C, TPT_B}},
        [2] = {0, {TPT_AB, TPT_B, TPT_BC, TPT_A, TPT_AB, TPT_C, TPT_BC}},
        [3] = {1, {TPT_CA, TPT_A, TPT_BC, TPT_B, TPT_CA, TPT_BC, TPT_C}},
        [4] = {0, {TPT_CA, TPT_BC, TPT_C, TPT_CA, TPT_A, TPT_BC, TPT_B}},
        [5] = {1, {TPT_A, TPT_AB, TPT_C, TPT_BC, TPT_AB, TPT_B, TPT_BC}},
        [6] = {1, {TPT_CA, TPT_AB, TPT_C, TPT_B, TPT_CA, TPT_A, TPT_AB}},
    };
    int mask = a->lit | (b->lit << 1) | (c->lit << 2);
    const SplitParts *part = &parts[mask & 7];

    ToonCutPoint *slot;
    if (split->next == list - stride &&
        split->window != split->points + TOON_ADVANCES) {
        slot = split->window + 1;
    } else {
        slot = split->points;
        copy_toon_pt(&slot[TPT_A], a, u0, v0);
        copy_toon_pt(&slot[TPT_B], b, u1, v1);
        if (a->lit != b->lit) {
            compute_toon_cut(a, u0, v0, b, u1, v1, &slot[TPT_AB]);
        }
    }
    split->window = slot;
    split->next = list;
    copy_toon_pt(&slot[TPT_C], c, u2, v2);
    if (b->lit != c->lit) {
        compute_toon_cut(b, slot[TPT_B].u, slot[TPT_B].v, c, u2, v2,
                         &slot[TPT_BC]);
    }
    if (c->lit != a->lit) {
        compute_toon_cut(c, u2, v2, a, slot[TPT_A].u, slot[TPT_A].v,
                         &slot[TPT_CA]);
    }

    uint32_t light = s_toon_colors[1];
    uint32_t dark = s_toon_colors[0];
    uint32_t swap_eol =
        (uint32_t)part->quad_lit * (SHINE_PVR_EOL ^ SHINE_PVR_VERTEX);
    uint32_t middle = s_toon_colors[(unsigned)part->quad_lit];
    const Uint8 *o = part->order;
    send_toon_cut_pt(sq + 0, &slot[o[0]], light, SHINE_PVR_VERTEX, textured);
    send_toon_cut_pt(sq + 8, &slot[o[1]], light, SHINE_PVR_VERTEX, textured);
    send_toon_cut_pt(sq + 16, &slot[o[2]], light, SHINE_PVR_EOL ^ swap_eol,
                     textured);
    send_toon_cut_pt(sq + 24, &slot[o[3]], middle, SHINE_PVR_VERTEX ^ swap_eol,
                     textured);
    send_toon_cut_pt(sq + 32, &slot[o[4]], dark, SHINE_PVR_VERTEX, textured);
    send_toon_cut_pt(sq + 40, &slot[o[5]], dark, SHINE_PVR_VERTEX, textured);
    send_toon_cut_pt(sq + 48, &slot[o[6]], dark, SHINE_PVR_EOL, textured);
    return sq + 56;
}

static __attribute__((noinline)) uint32_t *
flat_toon_triangle(const ToonCorner *tri, uint32_t *sq,
                   const ToonCutPoint *prior, ToonCutPoint *save)
{
    return shine_sq_emit_cel_face(sq, &s_toon_light.screen, tri, s_toon_colors,
                                  prior, save);
}

/* Keep UV conversion out of the back-face loop. Only the split case ever
 * needs all three coordinates and the previous light boundary. */
static __attribute__((noinline)) uint32_t *
draw_cel_surface(const Sint16 *p, const ToonVertex *vertices, unsigned strips,
                 float scale, uint32_t *sq)
{
    return shine_sq_emit_cel_strips(sq, vertices, p, strips, scale,
                                    s_toon_colors, &s_toon_light.screen);
}

/* Only the general clip and split path needs the sliding cut windows.
 * Keep its stack frame out of the two common, fully visible loops. */
static __attribute__((noinline)) uint32_t *
draw_general_strips(const Sint16 *list, const ToonVertex *verts,
                    uint32_t strips_word, ShineSqStream *stream, uint32_t *sq,
                    float uv_scale, bool textured, bool lit, bool clipped)
{
    uint32_t count = strips_word & 0x3fffU;
    uint32_t user_skip = (strips_word >> 14) & 3U;
    int stride = textured ? 3 : 1;
    ToonSplitState split;
    split.next = NULL;
    split.window = split.points;
    split.last_flat = split.corners_flat;
    split.edge_flat = split.cuts_flat;

    while (count-- > 0U) {
        int len = *list++;
        float winding = (len < 0) ? -1.0F : 1.0F;
        int n = (len < 0 ? -len : len) - 2;
        if (n <= 0) {
            break;
        }
        sq = cnk_sq_reserve(stream, sq, 10);

        const ToonVertex *a = &verts[(uint16_t)list[0]];
        float u0 = textured ? (float)list[1] * uv_scale : 0.0F;
        float v0 = textured ? (float)list[2] * uv_scale : 0.0F;
        list += stride;

        const ToonVertex *b = &verts[(uint16_t)list[0]];
        float u1 = textured ? (float)list[1] * uv_scale : 0.0F;
        float v1 = textured ? (float)list[2] * uv_scale : 0.0F;
        list += stride;

        float dx = a->sx - b->sx, dy = a->sy - b->sy;
        int emitted = 0;
        do {
            const ToonVertex *c = &verts[(uint16_t)list[0]];
            float u2 = textured ? (float)list[1] * uv_scale : 0.0F;
            float v2 = textured ? (float)list[2] * uv_scale : 0.0F;
            list += stride + (int)user_skip;

            bool near_ok =
                !clipped || (a->z > 1.0F && b->z > 1.0F && c->z > 1.0F);
            float ex = shz_opaquef(b->sx - c->sx);
            float ey = shz_opaquef(b->sy - c->sy);
            bool front = near_ok && ((dy * -ex + dx * ey) * winding < 0.0F);

            if (front) {
                if (!lit || (a->lit == b->lit && b->lit == c->lit)) {
                    uint32_t col = s_toon_colors[lit ? a->lit : 1];
                    if (!emitted) {
                        sq = emit_toon_vtx(sq, SHINE_PVR_VERTEX, a->sx, a->sy,
                                           a->ooz, u0, v0, col, textured);
                    }
                    sq = emit_toon_vtx(sq, SHINE_PVR_VERTEX, b->sx, b->sy,
                                       b->ooz, u1, v1, col, textured);
                    emitted = 1;
                } else {
                    if (emitted) {
                        sq = emit_toon_vtx(sq, SHINE_PVR_EOL, b->sx, b->sy,
                                           b->ooz, u1, v1,
                                           s_toon_colors[b->lit], textured);
                        emitted = 0;
                    }
                    if (textured && s_toon_light.flat_texture) {
                        ToonCorner *tri;
                        const ToonCutPoint *prior = NULL;
                        if (split.next == list - 3 &&
                            split.last_flat !=
                                split.corners_flat + TOON_ADVANCES) {
                            tri = split.last_flat + 1;
                            prior = split.edge_flat;
                        } else {
                            tri = split.corners_flat;
                            tri[0] = (ToonCorner){a, u0, v0};
                            tri[1] = (ToonCorner){b, u1, v1};
                        }
                        tri[2] = (ToonCorner){c, u2, v2};
                        split.next = list;
                        split.last_flat = tri;
                        split.edge_flat =
                            split.cuts_flat + (prior == split.cuts_flat);
                        sq =
                            flat_toon_triangle(tri, sq, prior, split.edge_flat);
                    } else {
                        sq = split_toon_triangle(a, b, c, u0, v0, u1, v1, u2,
                                                 v2, sq, &split, list, stride,
                                                 textured);
                    }
                }
            } else if (emitted) {
                uint32_t col = s_toon_colors[lit ? b->lit : 1];
                sq = emit_toon_vtx(sq, SHINE_PVR_EOL, b->sx, b->sy, b->ooz, u1,
                                   v1, col, textured);
                emitted = 0;
            }

            dx = ex;
            dy = ey;
            winding = -winding;
            a = b;
            u0 = u1;
            v0 = v1;
            b = c;
            u1 = u2;
            v1 = v2;
        } while (--n);

        if (emitted) {
            uint32_t col = s_toon_colors[lit ? b->lit : 1];
            sq = emit_toon_vtx(sq, SHINE_PVR_EOL, b->sx, b->sy, b->ooz, u1, v1,
                               col, textured);
        }
    }
    return sq;
}

static __attribute__((noinline)) uint32_t *
draw_outline_surface(const Sint16 *list, const ToonVertex *vertices,
                     unsigned count, uint32_t *sq)
{
    return shine_sq_emit_outline(sq, vertices, list, count, s_toon_colors[1]);
}

static __attribute__((noinline)) uint32_t *
draw_unlit_surface(const Sint16 *list, const ToonVertex *vertices,
                   unsigned count, float scale, uint32_t *sq)
{
    return shine_sq_emit_unlit_uv(sq, vertices, list, count, s_toon_colors[1],
                                  scale);
}

static inline __attribute__((always_inline)) uint32_t *
draw_toon_strips(const Sint16 *list, const ToonVertex *verts,
                 uint32_t strips_word, ShineSqStream *stream, uint32_t *sq,
                 float uv_scale, bool textured, bool lit, bool clipped)
{
    uint32_t count = strips_word & 0x3fffU;
    uint32_t user_skip = (strips_word >> 14) & 3U;
    if (!clipped && !user_skip) {
        if (!lit) {
            return textured
                       ? draw_unlit_surface(list, verts, count, uv_scale, sq)
                       : draw_outline_surface(list, verts, count, sq);
        }
        if (textured && s_toon_light.flat_texture) {
            return draw_cel_surface(list, verts, count, uv_scale, sq);
        }
    }
    return draw_general_strips(list, verts, strips_word, stream, sq, uv_scale,
                               textured, lit, clipped);
}

static bool toon_solid_promotable(Int flags, bool textured)
{
    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    uint32_t isp = _nj_current_ctx_->ISPPARAMBUFFER;
    uint32_t tcw = _nj_current_ctx_->TexturePARAMBUFFER;
    const uint32_t src_over =
        (4U << PVR_TSP_SRC_SHIFT) | (5U << PVR_TSP_DST_SHIFT);
    if ((isp & (PVR_ISP_DEPTH_MASK | PVR_ISP_ZWRITE_DIS)) !=
        (6U << PVR_ISP_DEPTH_SHIFT)) {
        return false;
    }
    if ((tsp & (PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_SRC_SEL |
                PVR_TSP_DST_SEL)) != src_over) {
        return false;
    }
    if (textured) {
        if ((tcw & PVR_TCW_FMT_MASK) != (1U << PVR_TCW_FMT_SHIFT) &&
            !(tsp & PVR_TSP_IGNORE_ALPHA)) {
            return false; /* Only RGB565 or IgnoreTexA has no texture alpha */
        }
        if ((tsp & PVR_TSP_FILTER_MASK) >= (2U << PVR_TSP_FILTER_SHIFT)) {
            return false;
        }
    }
    return (s_toon_colors[1] >> 24) == 255U &&
           ((flags & STRIP_IGNORE_LIGHT) || (s_toon_colors[0] >> 24) == 255U);
}

static bool open_toon_strip(Int flags, bool textured, Int count, bool promote,
                            uint32_t triangles, ShineSqStream **out_stream,
                            ShineHwList *actual_list, uint32_t **out_sq)
{
    if (count <= 0) {
        return false;
    }
    bool trans = (flags & STRIP_USE_ALPHA) != 0;
    uint32_t isp_cull = _nj_current_ctx_->ISPPARAMBUFFER & PVR_ISP_CULL_MASK;
    s_toon_light.flat_texture = (textured && !(flags & STRIP_IGNORE_LIGHT) &&
                                 isp_cull == (1U << PVR_ISP_CULL_SHIFT))
                                    ? 1
                                    : 0;

    bool promoted = false;
    if (trans && promote && toon_solid_promotable(flags, textured)) {
        trans = false;
        promoted = true;
    }

    ShineHwList req =
        trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
    /* A flat light cut is five vertices. Gouraud emits a triangle and
     * a quad. Only deferred lists need a reservation in system RAM. */
    uint32_t bound = 1;
    if (trans) {
        unsigned per = flags & STRIP_IGNORE_LIGHT  ? 3U
                       : s_toon_light.flat_texture ? 5U
                                                   : 7U;
        bound += per * triangles;
    }
    ShineSqStream *stream = ninja_model_stream(req, bound, actual_list);
    if (!stream) {
        return false;
    }

    *out_stream = stream;
    CnkPolyHeaderCfg cfg = {
        .trans = (*actual_list != SHINE_HW_LIST_OPAQUE_POLY),
        .textured = textured,
        .gouraud = !s_toon_light.flat_texture,
        .offset = false,
        .color_fmt = CNK_COLOR_PACKED,
        .face_color = NULL,
        .offset_color = NULL,
    };
    uint32_t words[4];
    build_cnk_poly_words(&cfg, *actual_list, words);
    if (promoted) {
        words[0] &= ~(PVR_PCW_SHADOW | PVR_PCW_VOLUMES);
    }
    if (*actual_list == SHINE_HW_LIST_TRANS_POLY &&
        (words[0] & PVR_PCW_SHADOW) != 0U) {
        if (s_receiver.active) {
            s_receiver.emitted_tp = 1;
        } else {
            cover_current_cnk_tm_model();
        }
    }

    uint32_t *cur_ptr = stream->sq;
    uint32_t cur_epoch = ninja_stream_epoch[*actual_list];
    uint32_t *sq = shine_sq_prepare(stream);
    if (s_toon_hdr_cache.valid && s_toon_hdr_cache.list == *actual_list &&
        s_toon_hdr_cache.cursor == cur_ptr &&
        s_toon_hdr_cache.epoch + 1U == cur_epoch &&
        s_toon_hdr_cache.words[0] == words[0] &&
        s_toon_hdr_cache.words[1] == words[1] &&
        s_toon_hdr_cache.words[2] == words[2] &&
        s_toon_hdr_cache.words[3] == words[3]) {
        s_toon_hdr_cache.epoch = cur_epoch;
        *out_sq = sq;
        return true;
    }

    sq = emit_cnk_header_words(sq, words, &cfg);
    s_toon_hdr_cache.valid = true;
    s_toon_hdr_cache.list = *actual_list;
    s_toon_hdr_cache.epoch = cur_epoch;
    s_toon_hdr_cache.words[0] = words[0];
    s_toon_hdr_cache.words[1] = words[1];
    s_toon_hdr_cache.words[2] = words[2];
    s_toon_hdr_cache.words[3] = words[3];
    *out_sq = sq;
    return true;
}

static void close_toon_strip(ShineSqStream *stream, uint32_t *sq)
{
    cnk_sq_finish(stream, sq);
    s_toon_hdr_cache.cursor = sq;
    s_toon_light.flat_texture = 0;
}

void begin_toon_draw(void)
{
    s_palette.ready = 0;
    s_palette.select = 0;
    s_palette.attr = 0;
    s_palette.attr_valid = 0;
    s_palette.body = NULL;
    if (s_receiver.body && (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) &&
        (_nj_constant_attr_and_ & (STRIP_IGNORE_LIGHT << 8)) &&
        (_nj_constant_attr_or_ & ((STRIP_IGNORE_LIGHT | STRIP_USE_ALPHA)
                                  << 8)) == (STRIP_USE_ALPHA << 8)) {
        s_palette.body = s_receiver.body;
    }
#if SHINE_SCENERY
    s_toon_promote = !s_palette.body && actors_opaque_allowed();
#endif
    s_toon_shadow_ready = 0;
    ninja_ensure_ta_ready();
    s_toon_hdr_cache.valid = false;
}

static __attribute__((noinline)) bool hidden_toon_chunk(const ToonVertex *v,
                                                        Int count)
{
    if (count != s_cnk_clip_vtx || count < 8 ||
        s_toon_light.screen.cx != 320.0F || s_toon_light.screen.cy != 240.0F ||
        s_toon_light.screen.scale_x != _nj_screen_.dist * _nj_scr_aspect_x_ ||
        s_toon_light.screen.scale_y != _nj_screen_.dist * _nj_scr_aspect_y_) {
        return false;
    }
    float left = v[0].sx, right = left, top = v[0].sy, bottom = top;
    float nearest = v[0].ooz, farthest = nearest;
    if (!main_view_offscreen(left, top, right, bottom)) {
        return false;
    }
    for (Int i = 1; i < count; ++i) {
        float x = v[i].sx, y = v[i].sy, z = v[i].ooz;
        if (x < left) {
            left = x;
        } else if (x > right) {
            right = x;
        }
        if (y < top) {
            top = y;
        } else if (y > bottom) {
            bottom = y;
        }
        if (z > nearest) {
            nearest = z;
        } else if (z < farthest) {
            farthest = z;
        }
        if ((i & 7) == 0 && !main_view_offscreen(left, top, right, bottom)) {
            return false;
        }
    }
    return nearest <= 2.0F * farthest &&
           main_view_offscreen(left - 1.0F, top - 1.0F, right + 1.0F,
                               bottom + 1.0F);
}

static __attribute__((noinline)) bool local_toon_strips(const Sint16 *list,
                                                        uint32_t strips_word,
                                                        Int type,
                                                        Int chunk_verts)
{
    uint32_t count = strips_word & 0x3fffU;
    uint32_t user_skip = (strips_word >> 14) & 3U;
    int stride = (type == CNK_CS) ? 1 : 3;
    for (uint32_t i = 0; i < count; ++i) {
        int len = *list++;
        if (len < 0) {
            len = -len;
        }
        if (len < 3) {
            break;
        }
        for (int j = 0; j < len; ++j, list += stride) {
            if ((uint16_t)*list >= (uint32_t)chunk_verts) {
                return false;
            }
            if (j >= 2) {
                list += user_skip;
            }
        }
    }
    return true;
}

static __attribute__((noinline)) void
draw_body_batches(const ReceiverJoint *joint, ToonVertex *vertices)
{
    const BodyColorEntry *last = NULL;
    const BodyBatch *batch = joint->begin;
    bool promote = s_receiver.solid && !joint->with_head;
    if (s_palette.color_gen != s_toon_color_gen) {
        s_palette.color_gen = s_toon_color_gen;
        s_palette.ready = 0;
    }
    do {
        unsigned i = batch->paint;
        const BodyPaint *paint = s_receiver.body->paints + i;
        BodyColorEntry *entry = s_palette.colors + i;
        if (!(s_palette.ready & (1U << i))) {
            Uint32 color = paint->color;
            njCnkSetMaterial((paint->attr & ~7U) | 1U, &color,
                             (NJS_ARGB *)s_toon_diffuse, NULL, NULL);
            s_palette.attr = paint->attr;
            s_palette.attr_valid = 1;
            pack_toon_strip_colors(paint->unlit);
            __builtin_memcpy(entry->diffuse, s_toon_diffuse,
                             sizeof(s_toon_diffuse));
            entry->light = s_toon_colors[1];
            entry->dark = s_toon_colors[0];
            s_palette.ready |= 1U << i;
        } else {
            if (!s_palette.attr_valid ||
                ((paint->attr ^ s_palette.attr) & 0xff00U)) {
                njSetkmCnkBlendMode(paint->attr);
                s_palette.attr = paint->attr;
                s_palette.attr_valid = 1;
            }
            s_toon_colors[1] = entry->light;
            if (!paint->unlit) {
                s_toon_colors[0] = entry->dark;
            }
        }
        last = entry;
        if (batch->select && batch->select != s_palette.select) {
            njSetkmCnkTextureNum(batch->select & 0xffffU, batch->select >> 16);
            s_palette.select = batch->select;
        }

        ShineSqStream *stream;
        ShineHwList actual;
        uint32_t *sq;
        uint32_t est = batch->triangles;
        if (open_toon_strip(STRIP_USE_ALPHA | paint->unlit, batch->format != 0,
                            batch->count, promote, est, &stream, &actual,
                            &sq)) {
            float scale = batch->format == 1 ? 1.0F / 256.0F : 1.0F / 1024.0F;
            sq = draw_toon_strips(batch->list, vertices, batch->count, stream,
                                  sq, scale, batch->format != 0, !paint->unlit,
                                  false);
            close_toon_strip(stream, sq);
        }
    } while (++batch != joint->finish);

    if (last) {
        __builtin_memcpy(s_toon_diffuse, last->diffuse, sizeof(s_toon_diffuse));
    }
}

/* The baker proves a single vertex chunk and a contiguous polygon list.
 * 'back' is measured in halfwords from the vertex list. Each program names
 * live material, texture and strip locations, even on a relocated skeleton.
 * Slots are re-used across joints. LOCAL is only a proof about indices. */
typedef struct {
    uint16_t back;
    uint8_t corners, op;
} ModelRun;

typedef struct {
    uint16_t extra;
    uint8_t prefix, mode;
} ModelOp;

_Static_assert(sizeof(ModelRun) == 4 && sizeof(ModelOp) == 4,
               "Eight model instructions per SH-4 line");

enum {
    RUN_FORMAT = 3,
    RUN_MATERIAL = 4,
    RUN_TEXTURE = 8,
    RUN_BLEND = 16,
    RUN_LOCAL = 32,
    RUN_LAST = 64
};

#if SHINE_SCENERY && (defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST))
#include "shine_models.inc"
#endif

static inline const ModelOp *model_op(const ModelRun *run)
{
#if SHINE_SCENERY && MODEL_RUNS
    return run ? model_ops + run->op : NULL;
#else
    (void)run;
    return NULL;
#endif
}

/* The current joint's rectangle bounds a translucent shadow receiver only
 * if the run reads no earlier joint's points. */
static inline void cover_cnk_tm_run(const ModelOp *op)
{
    if (op && !(op->mode & RUN_LOCAL)) {
        ninja_mark_tm_all_tiles();
    } else {
        cover_current_cnk_tm_model();
    }
}

static inline const ModelRun *model_program(const CnkModel *model)
{
#if SHINE_SCENERY && MODEL_RUNS
    const Uint32 *v = (const Uint32 *)model->vlist;
    if (!v || !model->plist) {
        return NULL;
    }
    unsigned end = 1U + (v[0] >> 16);
    /* Don't follow an embedded index on a user model, temporary copy or
     * split draw. The compiler also checks these offsets before tagging. */
    if ((uintptr_t)v + 4U * (end + 1U) != (uintptr_t)model) {
        return NULL;
    }
    Uint32 tag = v[end];
    unsigned index = (tag >> 16) ^ 0x8000U;
    if ((Uint16)tag != CNK_CE || index >= MODEL_RUNS) {
        return NULL;
    }
    const ModelRun *run = model_runs + index;
    if ((uintptr_t)model->plist + 2U * run->back == (uintptr_t)v) {
        return run;
    }
#else
    (void)model;
#endif
    return NULL;
}

/* A bound program already checked the extent and terminator. The
 * transform validated its stride and destination. Offset and continuation
 * can still indicate a shared vertex buffer, so check both before culling. */
static inline unsigned single_surface_count(const CnkModel *model,
                                            const ModelRun *program)
{
    if (!program) {
        return cnk_single_vlist_count(model);
    }
    const Uint32 *v = (const Uint32 *)model->vlist;
    return ((v[0] & VCHUNK_CONTINUED) | (Uint16)v[1]) ? 0U : v[1] >> 16;
}

typedef struct {
    NJS_ARGB *diffuse, *ambient, *specular;
    bool cached;
} MaterialTarget;

typedef struct {
    Sint16 *next;
    const ModelRun *run;
    unsigned depth;
    Sint16 *returns[7];
} ModelCursor;

static inline void start_model(ModelCursor *cursor, Sint16 *p,
                               const ModelRun *program)
{
    cursor->next = p;
    cursor->run = program;
    cursor->depth = 0;
}

/* Dynamic lists and the list cache still have full Ninja semantics.
 * Keep this decoder outside the compiled strip loops. */
static __attribute__((noinline)) Sint16 *
interpret_material(ModelCursor *cursor, const MaterialTarget *target)
{
    Sint16 *p = cursor->next;
    for (;;) {
        unsigned header = (Uint16)*p++;
        unsigned type = header & 255U;
        if (header == CNK_CE || (target->cached && type == CNK_CB_CP)) {
            if (header != CNK_CE) {
                s_plist_cache[header >> 8] = p;
            }
            if (!cursor->depth) {
                return NULL;
            }
            p = cursor->returns[--cursor->depth];
        } else if (type < CNK_TINYOFF) {
            if (type == CNK_CB_BA) {
                njSetkmCnkBlendMode(header);
            } else if (target->cached && type == CNK_CB_DP &&
                       cursor->depth < 7) {
                Sint16 *cached = s_plist_cache[header >> 8];
                if (cached) {
                    cursor->returns[cursor->depth++] = p;
                    p = cached;
                }
            }
        } else if (type < CNK_MATOFF) {
            Sint32 fmt = njSetkmCnkTextureNum(header, (Uint16)*p++);
            if (target->cached &&
                (fmt & NJD_TEXFMT_COLOR_MASK) == NJD_TEXFMT_BUMP &&
                (*p & 0x18)) {
                p += 8;
            }
        } else if (type < CNK_STRIPOFF) {
            unsigned words = (Uint16)*p++;
            njCnkSetMaterial(header, (Uint32 *)p, target->diffuse,
                             target->ambient, target->specular);
            p += words;
        } else {
            cursor->next = p + 1 + (Uint16)*p;
            return p - 1;
        }
    }
}

static inline Sint16 *begin_run(ModelCursor *cursor, const ModelOp *op,
                                const MaterialTarget *target)
{
    const ModelRun *run = cursor->run;
    if (!op) {
        return interpret_material(cursor, target);
    }
    Sint16 *p = cursor->next;
    Sint16 *strip = p + op->prefix;
    unsigned mode = op->mode;
    if (mode & RUN_MATERIAL) {
        njCnkSetMaterial((Uint16)p[0], (Uint32 *)(p + 2), target->diffuse,
                         target->ambient, target->specular);
    } else if (mode & RUN_BLEND) {
        njSetkmCnkBlendMode((Uint16)p[0]);
    }
    if (mode & RUN_TEXTURE) {
        njSetkmCnkTextureNum((Uint16)strip[-2], (Uint16)strip[-1]);
    }
    if (mode & RUN_LAST) {
        cursor->next = NULL;
    } else {
        cursor->run = run + 1;
        cursor->next = p + (run->back - run[1].back);
    }
    return strip;
}

static inline uint32_t run_bound(const ModelRun *run, const ModelOp *op,
                                 unsigned words, unsigned info, unsigned stride,
                                 unsigned per_triangle, unsigned per_vertex,
                                 unsigned header)
{
    if (!op) {
        return bound_strip_packets(words, info, stride, per_triangle,
                                   per_vertex);
    }
    unsigned corners = op->extra + run->corners;
    unsigned strips = info & 0x3fffU;
    return header + corners * per_vertex +
           (corners - 2U * strips) * per_triangle;
}

static void draw_toon_plist(Sint16 *words, Int clipped, ToonVertex *vertices,
                            bool hidden, Int last_chunk_verts,
                            const ModelRun *program)
{
    static const MaterialTarget target = {(NJS_ARGB *)s_toon_diffuse, NULL,
                                          NULL, false};
    ModelCursor cursor;
    start_model(&cursor, words, program);
    while (cursor.next) {
        const ModelRun *run = cursor.run;
        const ModelOp *op = model_op(run);
        Sint16 *strip = begin_run(&cursor, op, &target);
        if (!strip) {
            return;
        }
        Sint16 header = strip[0];
        Sint16 type = op ? CNK_CS + (op->mode & RUN_FORMAT) : header & 255;
        unsigned size = (Uint16)strip[1];
        unsigned info = (Uint16)strip[2];
        Sint16 *list = strip + 3;
        uint32_t strips = info & 0x3fffU;
        if (clipped < s_cnk_clip_vtx) {
            Uint32 h = (Uint16)header;
            if (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) {
                h &= _nj_constant_attr_and_;
                h |= _nj_constant_attr_or_;
            }
            Int flags = (Int)((Sint16)h >> 8);
            if (hidden && type <= CNK_CS_UVH &&
                (op ? (op->mode & RUN_LOCAL)
                    : local_toon_strips(list, info, type, last_chunk_verts))) {
                strips = 0U;
            }
            if (strips > 0U &&
                (type == CNK_CS_UVN || type == CNK_CS_UVH || type == CNK_CS)) {
                bool textured = (type != CNK_CS);
                bool unlit = (flags & STRIP_IGNORE_LIGHT) != 0;
                pack_toon_strip_colors(unlit ? 1 : 0);

                uint32_t est = op ? op->extra + run->corners - 2U * strips
                                  : max_strip_triangles(max_strip_vertices(
                                        size, info, textured ? 3U : 1U));
                ShineSqStream *stream;
                ShineHwList actual;
                uint32_t *sq;
                if (open_toon_strip(flags, textured, (Int)strips,
                                    s_toon_promote != 0, est, &stream, &actual,
                                    &sq)) {
                    if (actual == SHINE_HW_LIST_TRANS_POLY &&
                        !s_receiver.active && ninja_tm_tracking_needed() &&
                        !(op ? (op->mode & RUN_LOCAL)
                             : local_toon_strips(list, info, type,
                                                 last_chunk_verts))) {
                        ninja_mark_tm_all_tiles();
                    }
                    float uv_scale = (type == CNK_CS_UVN) ? (1.0F / 256.0F)
                                                          : (1.0F / 1024.0F);
                    sq = draw_toon_strips(list, vertices, info, stream, sq,
                                          uv_scale, textured, !unlit,
                                          clipped != 0);
                    close_toon_strip(stream, sq);
                }
            }
        }
    }
}

static Int draw_toon_vlist(const Sint16 *list, ToonVertex *vertices,
                           uint32_t cap, Int *out_last_count,
                           ToonVertex **out_last_dst)
{
    Int type;
    while ((type = *list++) != CNK_CE) {
        Int size = (Uint16)*list++;
        uint32_t offset = (Uint16)*list++;
        uint32_t count = (Uint16)*list++;
        uint32_t kind = (uint32_t)type & 0xffU;
        uint32_t stride = cnk_vkind_words(kind);
        if (!vertices || size < 1 || stride == 0U || offset > cap ||
            count > cap - offset || (uint32_t)(size - 1) < count * stride) {
            return -1;
        }
        if (!offset) {
            s_cnk_clip_num = 0;
            s_cnk_clip_vtx = 0;
        }
        ToonVertex *dest = vertices + offset;
        *out_last_count = (Int)count;
        *out_last_dst = dest;
        _nj_calc_vertex_ += (Int)count;
        Int clipped = 0;
        switch (kind) {
        case CNK_CV_VN:
            clipped = transform_toon_vertices_lit((const Float *)list, dest,
                                                  (Int)count);
            break;
        case CNK_CV:
            clipped = transform_toon_vertices_unlit((const Float *)list, dest,
                                                    (Int)count);
            break;
        default:
            return -1;
        }
        s_cnk_clip_num += clipped;
        s_cnk_clip_vtx += (Int)count;
        list += size * 2 - 2;
    }
    return 0;
}

static __attribute__((noinline)) const ReceiverJoint *
cover_receiver_joint(const CnkModel *model)
{
    const PlayerBody *body = s_receiver.body;
    const ReceiverJoint *joint = body->joints + s_receiver.next;
    if (s_receiver.next == body->count || joint->vertices != model->vlist ||
        joint->polygons != model->plist) {
        s_receiver.body = NULL;
        s_receiver.active = 0;
        s_receiver.solid = 0;
        s_receiver.fallback = 1;
        return NULL;
    }
    if (s_receiver.active) {
        ShineReceiver box =
            shine_pvr_receiver_joint(joint->center, joint->half);
        if (!s_receiver.has_bounds) {
            s_receiver.bounds = box;
            s_receiver.has_bounds = 1;
        } else {
            shine_pvr_receiver_extend(&s_receiver.bounds, box);
        }
    }
    ++s_receiver.next;
    return joint;
}

static __attribute__((noinline)) void
project_receiver_joint(const ReceiverJoint *joint, ToonVertex *vertices,
                       Int *out_last_count, ToonVertex **out_last_dst)
{
    const Sint32 *v = joint->vertices;
    unsigned offset = (Uint16)v[1];
    unsigned count = (Uint32)v[1] >> 16;
    unsigned first = joint->lit_first, end = joint->lit_end;
    ToonVertex *dest = vertices + offset;
    Int clipped = 0;
    if (first != end) {
        clipped =
            transform_toon_vertices_lit((const Float *)(v + 2 + 6 * first),
                                        dest + first, (Int)(end - first));
    }
    clipped +=
        transform_toon_vertices_unlit(joint->outline, first ? dest : dest + end,
                                      (Int)(count - (end - first)));
    if (!offset) {
        s_cnk_clip_num = 0;
        s_cnk_clip_vtx = 0;
    }
    *out_last_count = (Int)count;
    *out_last_dst = dest;
    _nj_calc_vertex_ += (Int)count;
    s_cnk_clip_num += clipped;
    s_cnk_clip_vtx += (Int)count;
}

static Int draw_toon_chunk_model(CnkModel *model)
{
    if (!model) {
        return 0;
    }
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F) {
        if (njCnkModelClip(model) ||
            (!s_receiver.body &&
             scene_wall_hides_sphere(model->center.x, model->center.y,
                                     model->center.z, model->r))) {
            return -1;
        }
    }

    /* Project into Ninja's shared vertex buffer so hierarchical skinned joints
     * and two-pass motion walkers always see parent vertices. */
    ToonVertex *vertices = (ToonVertex *)(void *)_nj_vertex_buf_;
    uint32_t vcap = cnk_vbuf_capacity(sizeof(ToonVertex));

    Int last_count = 0;
    ToonVertex *last_dst = vertices;
    const ReceiverJoint *joint =
        s_receiver.body ? cover_receiver_joint(model) : NULL;
    if (joint && joint->outline) {
        project_receiver_joint(joint, vertices, &last_count, &last_dst);
    } else if (model->vlist) {
        if (draw_toon_vlist((const Sint16 *)model->vlist, vertices, vcap,
                            &last_count, &last_dst)) {
            return 0;
        }
    }

    Int clipped = s_cnk_clip_num;
    if (model->plist) {
        bool single_unclipped =
            model->vlist && ((Uint16)*model->vlist != CNK_CE) && !clipped &&
            (last_dst == vertices) && (last_count == s_cnk_clip_vtx) &&
            last_count > 0;
        prepare_cnk_tm_model(&vertices[0].sx, (uint32_t)last_count,
                             (uint32_t)sizeof(ToonVertex), single_unclipped);
        bool hidden = single_unclipped &&
                      main_view_offscreen(vertices[0].sx, vertices[0].sy,
                                          vertices[0].sx, vertices[0].sy) &&
                      hidden_toon_chunk(vertices, last_count);
        uint32_t isp_cull =
            _nj_current_ctx_->ISPPARAMBUFFER & PVR_ISP_CULL_MASK;
        if (joint && s_palette.body == s_receiver.body && joint->begin &&
            !hidden && !clipped && s_cnk_clip_vtx > 0 &&
            isp_cull == (1U << PVR_ISP_CULL_SHIFT)) {
            draw_body_batches(joint, vertices);
        } else {
            s_palette.select = 0;
            s_palette.attr = 0;
            s_palette.attr_valid = 0;
            draw_toon_plist(model->plist, clipped, vertices, hidden, last_count,
                            model_program(model));
        }
    }
    return 0;
}

static void draw_toon_chunk_object(CnkObject *object)
{
    while (object) {
        Uint32 flags = object->evalflags;
        if ((flags & EVAL_UNIT_TRANSFORM) == EVAL_UNIT_TRANSFORM) {
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = draw_toon_chunk_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    draw_toon_chunk_object(object->child);
                }
            }
        } else {
            njPushMatrixEx();
            if (!(flags & NJD_EVAL_UNIT_POS)) {
                njTranslateEx((NJS_VECTOR *)object->pos);
            }
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                njRotateEx(object->ang, (Sint32)(flags & NJD_EVAL_ZXY_ANG));
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) {
                njScaleEx((NJS_VECTOR *)object->scl);
            }
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = draw_toon_chunk_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    draw_toon_chunk_object(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void draw_toon_model(void *model)
{
    begin_toon_draw();
    draw_toon_chunk_model((CnkModel *)model);
    ninja_flush_stream();
}

void draw_toon_joint(void *mesh)
{
    draw_toon_chunk_model((CnkModel *)mesh);
}

void draw_toon_object(void *object)
{
    begin_toon_draw();
    SHZ_PREFETCH(object);
    draw_toon_chunk_object((CnkObject *)object);
    ninja_flush_stream();
}

/* Resolve the baked skater plans once when the PLAY image and vertex
 * buffer have their final addresses. No joint ownership map, adjacency
 * search or per-frame material decoding is needed. */
#if SKATER_PAIRS
/* Retain the live-buffer check at bind time. Indices can intentionally
 * reference another joint, so check the slot limit, not the local count. */
static bool valid_body_indices(const Sint16 *list, unsigned corners,
                               unsigned strips, unsigned stride)
{
    for (; strips; --strips) {
        int n = *list++;
        unsigned count = n < 0 ? (unsigned)-n : (unsigned)n;
        if (count < 3 || count > corners) {
            return false;
        }
        corners -= count;
        for (; count; --count, list += stride) {
            if ((uint16_t)list[0] >= (unsigned)s_receiver.capacity) {
                return false;
            }
        }
    }
    return corners == 0;
}

typedef struct {
    PlayerBody *body;
    const SkaterJoint *plan;
    BodyBatch *batch;
    unsigned count, nodes;
} SkaterBinding;

static bool bind_skater_joint(SkaterBinding *binding, const CnkModel *model)
{
    PlayerBody *body = binding->body;
    if (body->count >= binding->count) {
        return false;
    }
    const SkaterJoint *plan = binding->plan + body->count;
    const Sint32 *v = model->vlist;
    if ((uintptr_t)model + plan->back != (uintptr_t)body->model || !v ||
        ((Uint16)v[0] & ~VCHUNK_CONTINUED) != CNK_CV_VN ||
        ((Uint32)v[0] >> 16) != 6U * plan->count + 1U ||
        (Uint32)v[1] != ((Uint32)plan->count << 16 | plan->offset) ||
        (unsigned)plan->offset + plan->count > (unsigned)s_receiver.capacity ||
        model_program(model) != model_runs + plan->program) {
        return false;
    }
    ReceiverJoint *joint = body->joints + body->count++;
    joint->vertices = v;
    joint->polygons = model->plist;
    joint->with_head = plan->flags & BODY_HEAD;
    const int16_t *b = plan->bounds;
    joint->center = shz_vec3_scale(
        shz_vec3_init(b[0] + b[3], b[1] + b[4], b[2] + b[5]), 1.0F / 8192.0F);
    joint->half = shz_vec3_scale(
        shz_vec3_init(b[3] - b[0], b[4] - b[1], b[5] - b[2]), 1.0F / 8192.0F);
    joint->lit_first = plan->first;
    joint->lit_end = plan->end;
    joint->outline = NULL;
    unsigned size = plan->count - (plan->end - plan->first);
    if (size) {
        Float *out = body_outline + 3U * plan->outline;
        joint->outline = out;
        if (plan->flags & BODY_GATHER) {
            const Float *p =
                (const Float *)(v + 2 + (plan->first ? 0 : 6 * plan->end));
            for (unsigned i = 0; i < size; ++i, p += 6, out += 3) {
                __builtin_memcpy(out, p, 3U * sizeof(*out));
            }
        }
    }

    joint->begin = plan->flags & BODY_BATCH ? binding->batch : NULL;
    Uint32 diff = 0;
    Uint16 attr = 0;
    for (unsigned i = 0; i < plan->runs; ++i) {
        const ModelRun *run = model_runs + plan->program + i;
        const ModelOp *op = model_op(run);
        unsigned corners = op->extra + run->corners;
        const SkaterRun *src = skater_runs + plan->batch + i;
        const Sint16 *start = (const Sint16 *)v - run->back;
        const Sint16 *strip = start + op->prefix;
        const Sint16 *list = strip + 3;
        unsigned strips = (Uint16)strip[2];
        unsigned format = op->mode & RUN_FORMAT;
        if (strips != src->count ||
            !valid_body_indices(list, corners, strips, format ? 3U : 1U)) {
            return false;
        }
        if (!joint->begin) {
            continue;
        }
        if (op->mode & RUN_MATERIAL) {
            attr = (Uint16)start[0];
            if (attr & 1U) {
                __builtin_memcpy(&diff, start + 2, sizeof(diff));
            }
        }
        unsigned unlit = (src->paint & BODY_UNLIT) != 0;
        unsigned paint = src->paint & (BODY_PAINTS - 1U);
        body->paints[paint] = (BodyPaint){diff, attr, (Uint16)unlit};
        BodyBatch *batch = binding->batch++;
        batch->paint = (Uint8)paint;
        batch->count = (Uint16)strips;
        batch->format = (Uint8)format;
        batch->select = 0;
        if (op->mode & RUN_TEXTURE) {
            __builtin_memcpy(&batch->select, strip - 2, sizeof(batch->select));
        }
        batch->triangles = (Uint16)(corners - 2U * strips);
        batch->list = list;
    }
    joint->finish = binding->batch;
    return true;
}

static bool bind_skater_tree(SkaterBinding *binding, const CnkObject *node)
{
    for (; node; node = node->sibling) {
        if (++binding->nodes > BODY_NODES ||
            (node->model && !bind_skater_joint(binding, node->model))) {
            return false;
        }
        if (node->child && !bind_skater_tree(binding, node->child)) {
            return false;
        }
    }
    return true;
}
#endif

void skater_bodies_prepare(const struct Model *skating,
                           const struct Model *graffiti)
{
    s_receiver.body = NULL;
    s_receiver.active = 0;
    s_receiver.solid = 0;
    s_receiver.vertices = (ToonVertex *)(void *)_nj_vertex_buf_;
    s_receiver.capacity = _nj_vertex_num_;
    s_bodies[0].model = s_bodies[1].model = NULL;
#if SKATER_PAIRS
    if (!skating || !graffiti || (uintptr_t)skating == UINTPTR_MAX ||
        (uintptr_t)graffiti == UINTPTR_MAX || !s_receiver.vertices ||
        s_receiver.capacity <= 0) {
        return;
    }
    uintptr_t distance = (uintptr_t)graffiti - (uintptr_t)skating;
    for (unsigned i = 0; i < SKATER_PAIRS; ++i) {
        const SkaterPair *pair = skater_pairs + i;
        if (pair->distance != distance) {
            continue;
        }
        const SkaterJoint *plan = skater_joints + pair->first;
        for (unsigned k = 0; k < 2; ++k) {
            PlayerBody *body = s_bodies + k;
            body->model = k ? graffiti : skating;
            body->count = 0;
            SkaterBinding binding = {body, plan, body->batches,
                                     k ? pair->graffiti : pair->skating, 0};
            if (!bind_skater_tree(&binding, (const CnkObject *)body->model) ||
                binding.nodes != BODY_NODES || body->count != binding.count) {
                s_bodies[0].model = s_bodies[1].model = NULL;
                break;
            }
            plan += body->count;
            if (k) {
                return;
            }
        }
    }
#else
    (void)skating;
    (void)graffiti;
#endif
}

void skater_receiver_begin(const struct Model *model)
{
    s_receiver.next = 0;
    s_receiver.body = NULL;
    if (model && s_receiver.vertices == (ToonVertex *)(void *)_nj_vertex_buf_ &&
        s_receiver.capacity == _nj_vertex_num_ &&
        !(_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) &&
        (!(_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) ||
         ((_nj_constant_attr_and_ | _nj_constant_attr_or_) &
          (STRIP_IGNORE_LIGHT << 8)))) {
        if (model == s_bodies[0].model) {
            s_receiver.body = &s_bodies[0];
        } else if (model == s_bodies[1].model) {
            s_receiver.body = &s_bodies[1];
        }
    }
    const Uint32 mode = NJD_CONTROL_3D_SHADOW | CTRL3D_CNK_CONSTANT_ATTR;
    s_receiver.solid =
        s_receiver.body &&
        (_nj_control_3d_flag_ & ~NJD_CONTROL_3D_OFFSET_MATERIAL) == mode &&
        (_nj_constant_attr_and_ & 0xff00U) == 0xff00U &&
        (_nj_constant_attr_or_ & 0xff00U) == (STRIP_USE_ALPHA << 8) &&
        skater_opaque_allowed(model);
    bool shadowed = (_nj_control_3d_flag_ &
                     (NJD_CONTROL_3D_SHADOW | CTRL3D_TRANS_MODIFIER)) != 0U &&
                    ninja_tm_tracking_needed();
    s_receiver.active = (s_receiver.body != NULL && shadowed) ? 1 : 0;
    s_receiver.has_bounds = 0;
    s_receiver.fallback =
        (model != NULL && !s_receiver.body && shadowed) ? 1 : 0;
    s_receiver.emitted_tp = 0;
}

void skater_receiver_end(void)
{
    if (s_receiver.emitted_tp) {
        if (s_receiver.fallback || !s_receiver.active ||
            (s_receiver.body && s_receiver.next != s_receiver.body->count)) {
            ninja_mark_tm_all_tiles();
        } else if (s_receiver.has_bounds) {
            ninja_cover_tm_receiver(s_receiver.bounds);
        }
    }
    s_receiver.body = NULL;
    s_receiver.active = 0;
    s_receiver.solid = 0;
    s_receiver.has_bounds = 0;
    s_receiver.fallback = 0;
    s_receiver.emitted_tp = 0;
}

/* Traffic part batching. */
#if SHINE_SCENERY
enum { TRAFFIC_POINTS = 104, TRAFFIC_OUT_LEFT = 1, TRAFFIC_OUT_RIGHT = 2 };

int traffic_part_match(const struct Mesh *mesh, const struct Mesh *first,
                       int force_alpha)
{
    const CnkModel *part = (const CnkModel *)mesh;
    const CnkModel *reference = (const CnkModel *)first;
    const Sint32 *v = part->vlist;
    Int count = (Int)((Uint32)v[1] >> 16);
    if ((Uint16)v[0] != CNK_CV_VN || (Uint16)v[1] != 0 || count <= 0 ||
        count > _nj_vertex_num_ ||
        ((Uint32)v[0] >> 16) != 1U + 6U * (Uint32)count ||
        (Uint16)v[2 + 6 * count] != CNK_CE) {
        return 0;
    }
    const Sint16 *p = part->plist;
    Int kind = (p[0] & 255) - CNK_MATOFF;
    if (!((kind == 1 && p[1] == 2) || (kind == 3 && p[1] == 4))) {
        return 0;
    }
    const Sint16 *strip = p + 2 + p[1] + 2;
    Int flags = force_alpha ? (STRIP_USE_ALPHA << 8) : 0;
    if ((strip[-2] & 255) != CNK_TINYOFF || (strip[0] & 255) != CNK_CS_UVH ||
        (strip[0] & (STRIP_IGNORE_LIGHT << 8)) || strip[1] < 1 ||
        !plain_strips_word(strip[2]) || strip[2 + strip[1]] != CNK_CE ||
        __builtin_memcmp(p, reference->plist,
                         (size_t)(strip - p) * sizeof(*p)) != 0 ||
        ((strip[0] ^ reference->plist[strip - p]) & ~flags)) {
        return 0;
    }
    const Sint16 *end = strip + 2 + strip[1];
    p = strip + 3;
    for (int i = 0; i < strip[2]; ++i) {
        if (p == end) {
            return 0;
        }
        int raw = *p++;
        int len = (raw < 0) ? -raw : raw;
        if (len < 3 || 3 * len > end - p) {
            return 0;
        }
        for (; len; --len, p += 3) {
            if ((Uint16)*p >= (Uint32)count) {
                return 0;
            }
        }
    }
    return 1;
}

static inline uint8_t traffic_vertex_side(const ToonVertex *v)
{
    if (v->z <= 1.0F) {
        return TRAFFIC_OUT_LEFT | TRAFFIC_OUT_RIGHT;
    }
    if (v->z > 2048.0F ||
        shz_fabsf(v->x * s_toon_light.screen.scale_x) > (float)(1 << 21)) {
        return 0U;
    }
    if (v->sx < -10.0F && v->sx > -31992.0F) {
        return TRAFFIC_OUT_LEFT;
    }
    return (v->sx > 650.0F && v->sx < 31992.0F) ? TRAFFIC_OUT_RIGHT : 0U;
}

static uint32_t *draw_traffic_edge(const Sint16 *list, const ToonVertex *verts,
                                   Int count, Int strips, bool lit,
                                   bool clipped, ShineSqStream *stream,
                                   uint32_t *sq)
{
    uint8_t side[TRAFFIC_POINTS];
    uint8_t common = TRAFFIC_OUT_LEFT | TRAFFIC_OUT_RIGHT;
    for (Int i = 0; i < count; ++i) {
        side[i] = traffic_vertex_side(&verts[i]);
        common &= side[i];
    }
    if (common) {
        return sq;
    }

    const Sint16 *start = list;
    Int run = 0;
    for (Int i = 0; i < strips; ++i) {
        int raw = *list;
        int len = (raw < 0) ? -raw : raw;
        uint8_t mask = TRAFFIC_OUT_LEFT | TRAFFIC_OUT_RIGHT;
        const Sint16 *p = list + 1;
        for (int j = 0; j < len && mask; ++j, p += 3) {
            mask &= side[(uint16_t)*p];
        }
        if (!mask) {
            if (!run) {
                start = list;
            }
            ++run;
        } else if (run) {
            sq = draw_toon_strips(start, verts, (uint32_t)run, stream, sq,
                                  1.0F / 1024.0F, true, lit, clipped);
            run = 0;
        }
        list += 1 + 3 * len;
    }
    if (run) {
        sq = draw_toon_strips(start, verts, (uint32_t)run, stream, sq,
                              1.0F / 1024.0F, true, lit, clipped);
    }
    return sq;
}

int traffic_part_draw(struct Mesh *mesh, int reuse)
{
    enum { MATCHED_PAINT = 1, MATCHED_FLAT = 2 };
    CnkModel *model = (CnkModel *)mesh;
    if (model->r > 0.0F &&
        scene_wall_hides_sphere(model->center.x, model->center.y,
                                model->center.z, model->r)) {
        return reuse;
    }
    const Sint32 *v = model->vlist;
    Int count = (Int)((Uint32)v[1] >> 16);
    ToonVertex *vertices =
        ((uint32_t)count <= NINJA_SCRATCH_BYTES / sizeof(ToonVertex))
            ? (ToonVertex *)(void *)ninja_scratch
            : (ToonVertex *)(void *)_nj_vertex_buf_;

    _nj_calc_vertex_ += count;
    Int clipped =
        transform_toon_vertices_lit((const Float *)(v + 2), vertices, count);
    s_cnk_clip_num = clipped;
    s_cnk_clip_vtx = count;
    Sint16 *p = model->plist;
    if (clipped == count) {
        draw_toon_plist(p, clipped, vertices, false, count,
                        model_program(model));
        return 0;
    }
    bool hidden = !clipped && hidden_toon_chunk(vertices, count);
    Sint16 *strip = p + 2 + p[1] + 2;

    Uint32 h = (Uint16)*strip;
    if (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) {
        h &= _nj_constant_attr_and_;
        h |= _nj_constant_attr_or_;
    }
    Int flags = (Int)((Sint16)h >> 8);
    bool unlit = (flags & STRIP_IGNORE_LIGHT) != 0;

    if (!reuse || unlit) {
        njCnkSetMaterial((Uint32)(Uint16)p[0], (Uint32 *)(p + 2),
                         (NJS_ARGB *)s_toon_diffuse, NULL, NULL);
        njSetkmCnkTextureNum((Uint32)(Uint16)strip[-2],
                             (Uint32)(Uint16)strip[-1]);
        pack_toon_strip_colors(unlit ? 1 : 0);
    }
    if (hidden) {
        return unlit ? 0 : reuse;
    }

    /* The fleet binder checked the entire material and texture prefix.
     * Only the pose changes between matching wheels. */
    bool opaque = !unlit && !(flags & STRIP_USE_ALPHA);
    ShineSqStream *stream = NULL;
    uint32_t *sq;
    if (opaque && reuse == MATCHED_FLAT && s_toon_hdr_cache.valid) {
        stream = ninja_continue_opaque(s_toon_hdr_cache.cursor,
                                       s_toon_hdr_cache.epoch);
    }
    if (stream) {
        sq = shine_sq_prepare(stream);
        s_toon_light.flat_texture = 1;
    } else {
        prepare_cnk_tm_model(&vertices[0].sx, (uint32_t)count,
                             sizeof(ToonVertex), !clipped && count > 0);
        uint32_t est = max_strip_triangles(
            max_strip_vertices((Uint16)strip[1], (Uint16)strip[2], 3U));
        ShineHwList actual;
        if (!open_toon_strip(flags, true, strip[2], s_toon_promote != 0, est,
                             &stream, &actual, &sq)) {
            return 0;
        }
    }

    if ((clipped || vertices[0].sx < -64.0F || vertices[0].sx > 704.0F) &&
        count <= TRAFFIC_POINTS && _nj_screen_.w == 640.0F &&
        _nj_screen_.h == 480.0F && s_toon_light.screen.cx == 320.0F &&
        s_toon_light.screen.cy == 240.0F &&
        s_toon_light.screen.scale_x == _nj_screen_.dist * _nj_scr_aspect_x_ &&
        s_toon_light.screen.scale_y == _nj_screen_.dist * _nj_scr_aspect_y_) {
        sq = draw_traffic_edge(strip + 3, vertices, count, strip[2], !unlit,
                               clipped != 0, stream, sq);
    } else {
        sq = draw_toon_strips(strip + 3, vertices, (uint32_t)(Uint16)strip[2],
                              stream, sq, 1.0F / 1024.0F, true, !unlit,
                              clipped != 0);
    }
    int next =
        opaque && s_toon_light.flat_texture ? MATCHED_FLAT : MATCHED_PAINT;
    close_toon_strip(stream, sq);
    return unlit ? 0 : next;
}
#endif

/* =========================================================================
 * PART 2: NEAR-Z (z = 1.0) TRIANGLE CLIPPER FOR EASY / SIMPLE / NORMAL
 * ========================================================================= */

typedef struct {
    float x, y, ooz;
    float vx, vy, vz;
    float u, v;
    float base_i, off_i;
    uint32_t argb, oargb;
} NearClipVtx;

static __attribute__((noinline)) uint32_t *
emit_near_clipped_tri(const NearClipVtx in[3], float winding,
                      bool cull_backface, bool is_intensity,
                      ShineSqStream *stream, uint32_t *sq)
{
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP) {
        return sq;
    }

    if (cull_backface) {
        float det =
            shz_vec3_triple(shz_vec3_init(in[2].vx, in[2].vy, in[2].vz),
                            shz_vec3_init(in[1].vx, in[1].vy, in[1].vz),
                            shz_vec3_init(in[0].vx, in[0].vy, in[0].vz)) *
            winding;
        if (det >= 0.0F) {
            return sq;
        }
    }

    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;

    /* Clip positions first. Most near cuts in a sky dome are wholly
     * outside one side of the viewport. Test the actual projected polygon
     * before interpolating colours and UVs or writing any packets. */
    typedef struct {
        float x, y;
        const NearClipVtx *a, *b;
        float t;
    } NearCorner;
    NearCorner poly[4];
    unsigned n = 0;
    for (int j = 2, i = 0; i < 3; j = i++) {
        bool j_in = in[j].vz > 1.0F;
        bool i_in = in[i].vz > 1.0F;
        if (j_in != i_in) {
            float t = (1.0F - in[j].vz) / (in[i].vz - in[j].vz);
            float vx = in[j].vx + (in[i].vx - in[j].vx) * t;
            float vy = in[j].vy + (in[i].vy - in[j].vy) * t;
            poly[n++] =
                (NearCorner){vx * sx + cx, vy * sy + cy, &in[j], &in[i], t};
        }
        if (i_in) {
            poly[n++] = (NearCorner){in[i].x, in[i].y, &in[i], NULL, 0.0F};
        }
    }
    if (n < 3U) {
        return sq;
    }
    if (_nj_screen_.w == 640.0F && _nj_screen_.h == 480.0F) {
        unsigned outside = 15U;
        for (unsigned i = 0; i < n && outside; ++i) {
            float x = poly[i].x, y = poly[i].y;
            outside &= (x < -4.0F) | (x > 644.0F) << 1 | (y < -4.0F) << 2 |
                       (y > 484.0F) << 3;
        }
        if (outside) {
            return sq;
        }
    }

    /* Turn the clipped quad into the winding-preserving strip 0,1,3,2. */
    sq = cnk_sq_reserve(stream, sq, 6);
    for (unsigned k = 0; k < n; ++k) {
        const NearCorner *p = &poly[(k >= 2 && n == 4) ? k ^ 1U : k];
        const NearClipVtx *a = p->a, *b = p->b;
        float t = p->t;
        float z = b ? 1.0F : a->ooz;
        float u = b ? a->u + (b->u - a->u) * t : a->u;
        float v = b ? a->v + (b->v - a->v) * t : a->v;
        uint32_t cmd = (k + 1 == n) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
        if (is_intensity) {
            float base =
                b ? a->base_i + (b->base_i - a->base_i) * t : a->base_i;
            float off = b ? a->off_i + (b->off_i - a->off_i) * t : a->off_i;
            sq = emit_pvr_vtx_intens(sq, cmd, p->x, p->y, z, u, v, base, off);
        } else {
            uint32_t base = b ? interpolate_argb(a->argb, b->argb, t) : a->argb;
            uint32_t off =
                b ? interpolate_argb(a->oargb, b->oargb, t) : a->oargb;
            sq = emit_pvr_vtx_packed(sq, cmd, p->x, p->y, z, u, v, base, off);
        }
    }
    _nj_draw_polygon_ += (Int)n;
    return sq;
}

/* =========================================================================
 * PART 3: EASY CHUNK RENDERER (`njCnkEasyDrawModel/Object`, Light Setters)
 * ========================================================================= */

static struct {
    Float lx, ly, lz;
    Float scale, ambient;
    NJS_ARGB lcolor;
    Float diffuse[4];
    Float specular[4];
    Int vtype;
} s_easy = {
    .lx = 0.0F,
    .ly = 0.0F,
    .lz = -1.0F,
    .scale = -1.0F,
    .ambient = 0.0F,
    .lcolor = {1.0F, 1.0F, 1.0F, 1.0F},
    .diffuse = {1.0F, 1.0F, 1.0F, 1.0F},
    .specular = {0.0F, 0.0F, 0.0F, 0.0F},
    .vtype = CNK_CE,
};

void njCnkSetEasyLight(Float x, Float y, Float z)
{
    s_easy.lx = x;
    s_easy.ly = y;
    s_easy.lz = z;
}

void njCnkSetEasyLightIntensity(Float inten, Float ambient)
{
    s_easy.scale = -inten;
    s_easy.ambient = ambient;
}

void njCnkSetEasyLightColor(Float r, Float g, Float b)
{
    s_easy.lcolor.r = r;
    s_easy.lcolor.g = g;
    s_easy.lcolor.b = b;
}

static __attribute__((noinline)) Int easy_transform_vlist(const Sint16 *data,
                                                          EasyVertex *vbuf,
                                                          uint32_t cap)
{
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;
    ShineProjection view = {sx, sy, cx, cy};

    Int last_type = CNK_CE;
    Int head;
    while ((head = *data++) != CNK_CE) {
        Int size = (Uint16)*data++;
        uint32_t offset = (Uint16)*data++;
        uint32_t count = (Uint16)*data++;
        Int type = head & ~VCHUNK_CONTINUED;
        uint32_t kind = (uint32_t)type & 0xffU;
        uint32_t stride = cnk_vkind_words(kind);
        if (!vbuf || size < 1 || stride == 0U || offset > cap ||
            count > cap - offset || (uint32_t)(size - 1) < count * stride) {
            return -1;
        }
        if (!(head & VCHUNK_CONTINUED)) {
            s_cnk_clip_num = 0;
            s_cnk_clip_vtx = 0;
        }
        last_type = (Int)kind;

        EasyVertex *dst = vbuf + offset;
        const bool alloc_lines = cnk_p1_cache_aligned(dst);
        const uint32_t *src = (const uint32_t *)data;
        Int clipped = 0;
        _nj_calc_vertex_ += (Int)count;

        if (kind == CNK_CV) {
            clipped = (Int)shine_project_unlit(&view, (const float *)src,
                                               (float *)dst, count, -1.0e6F);
        } else {
            shz_vec4_t light4 = shine_model_light(
                shz_vec3_init(s_easy.lx, s_easy.ly, s_easy.lz), s_easy.scale,
                s_easy.ambient);
            shz_vec3_t obj_light = shz_vec3_init(light4.x, light4.y, light4.z);
            float amb = s_easy.ambient;
            if (kind == CNK_CV_VN) {
                clipped = shine_project_lit(&view, light4, (const float *)src,
                                            (float *)dst, count, 1.0F);
                if (clipped < 0) {
                    /* A zero depth needs Ninja's sentinel on the split draw
                     * path.
                     */
                    clipped = 0;
                    for (uint32_t i = 0U; i < count; ++i, src += 6) {
                        SHZ_PREFETCH(src + 12);
                        shz_vec3_t v = shz_xmtrx_transform_point3(
                            shine_load3((const float *)src));
                        float ooz = (v.z != 0.0F) ? (1.0F / v.z) : -1.0e6F;
                        if (alloc_lines && (i & 1U) == 0U && i + 1U < count) {
                            shz_dcache_alloc_line(&dst[i]);
                        }
                        float inten =
                            shine_diffuse(light4, (const float *)(src + 3));
                        clipped += !(v.z > 1.0F);
                        dst[i].x = v.x * sx * ooz + cx;
                        dst[i].y = v.y * sy * ooz + cy;
                        dst[i].ooz = ooz;
                        dst[i].intensity = inten;
                    }
                }
            } else {
                for (uint32_t i = 0U; i < count; ++i) {
                    shz_vec3_t pos = shine_load3((const float *)src);
                    shz_vec3_t v = shz_xmtrx_transform_point3(pos);
                    float ooz = (v.z != 0.0F) ? (1.0F / v.z) : -1.0e6F;
                    if (alloc_lines && (i & 1U) == 0U && i + 1U < count) {
                        shz_dcache_alloc_line(&dst[i]);
                    }
                    dst[i].x = v.x * sx * ooz + cx;
                    dst[i].y = v.y * sy * ooz + cy;
                    dst[i].ooz = ooz;
                    if (!(v.z > 1.0F)) {
                        ++clipped;
                    }

                    switch (kind) {
                    case CNK_CV_VN_D8: {
                        SHZ_PREFETCH(src + 14);
                        float inten =
                            shine_diffuse(light4, (const float *)(src + 3));
                        dst[i].color = modulate_argb_float(src[6], inten, 1.0F);
                        src += 7;
                        last_type = CNK_CV_D8;
                        break;
                    }
                    case CNK_CV_VN_UF:
                    case CNK_CV_VN_NF:
                    case CNK_CV_VN_S5:
                    case CNK_CV_VN_S4:
                    case CNK_CV_VN_IN: {
                        SHZ_PREFETCH(src + 14);
                        dst[i].intensity =
                            shine_diffuse(light4, (const float *)(src + 3));
                        src += 7;
                        break;
                    }
                    case CNK_CV_D8:
                        dst[i].color = src[3];
                        src += 4;
                        break;
                    case CNK_CV_IN:
                        dst[i].intensity = u2f_bits(src[3]);
                        src += 4;
                        break;
                    case CNK_CV_UF:
                    case CNK_CV_NF:
                    case CNK_CV_S5:
                    case CNK_CV_S4:
                    case CNK_CV_SH:
                        dst[i].intensity = 1.0F;
                        src += 4;
                        break;
                    case CNK_CV_VN_SH: {
                        shz_vec3_t nrm = shine_load3((const float *)(src + 4));
                        float inten = amb + shz_vec3_dot(obj_light, nrm);
                        dst[i].intensity = (inten > amb) ? inten : amb;
                        src += 8;
                        break;
                    }
                    case CNK_CV_VNX:
                    case CNK_CV_VNX_D8:
                    case CNK_CV_VNX_UF: {
                        const Sint16 *sn = (const Sint16 *)(src + 3);
                        shz_vec3_t nrm =
                            shz_vec3_init((float)sn[0] * VNX_UNIT_SCALE,
                                          (float)sn[1] * VNX_UNIT_SCALE,
                                          (float)sn[2] * VNX_UNIT_SCALE);
                        float inten = amb + shz_vec3_dot(obj_light, nrm);
                        if (inten < amb) {
                            inten = amb;
                        }
                        if (kind == CNK_CV_VNX_D8) {
                            dst[i].color =
                                modulate_argb_float(src[5], inten, 1.0F);
                            last_type = CNK_CV_D8;
                            src += 6;
                        } else {
                            dst[i].intensity = inten;
                            src += (kind == CNK_CV_VNX_UF) ? 6 : 5;
                        }
                        break;
                    }
                    default:
                        dst[i].intensity = 1.0F;
                        break;
                    }
                }
            }
        }
        s_cnk_clip_num += clipped;
        if ((type & VCHUNK_PASS_BITS) == VCHUNK_LAST_PASS ||
            kind != CNK_CV_VN_NF) {
            s_cnk_clip_vtx += count;
        }
        data += size * 2 - 2;
    }
    return last_type;
}

static __attribute__((noinline)) uint32_t *
easy_emit_strips(const Sint16 *plist, const EasyVertex *vbuf, uint32_t info,
                 ShineSqStream *stream, uint32_t *sq, float uv_scale,
                 bool textured, bool is_d8, float d8_alpha_scale, bool clipped)
{
    uint32_t strips = info & 0x3fffU;
    uint32_t user_skip = (info >> 14) & 3U;
    uint32_t stride = textured ? 3U : 1U;

    float inv_sx = 1.0F, inv_sy = 1.0F;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;
    bool allow_near_clip =
        clipped && !(_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP);
    if (allow_near_clip) {
        float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
        float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
        inv_sx = (sx != 0.0F) ? (1.0F / sx) : 1.0F;
        inv_sy = (sy != 0.0F) ? (1.0F / sy) : 1.0F;
    }

    for (uint32_t s = 0U; s < strips; ++s) {
        int raw_len = *plist++;
        int len = (raw_len < 0) ? -raw_len : raw_len;
        if (len < 3) {
            break;
        }
        _nj_calc_polygon_ += len;
        sq = cnk_sq_reserve(stream, sq, 8);

        if (!clipped) {
            for (int k = 0; k < len; ++k) {
                const EasyVertex *v = &vbuf[(uint16_t)plist[0]];
                float tu = textured ? (float)plist[1] * uv_scale : 0.0F;
                float tv = textured ? (float)plist[2] * uv_scale : 0.0F;
                plist += stride;
                if (k >= 2) {
                    plist += user_skip;
                }
                uint32_t cmd =
                    (k == len - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
                if (is_d8) {
                    uint32_t c = v->color;
                    if (d8_alpha_scale < 0.999F) {
                        c = fade_argb_alpha(c, d8_alpha_scale);
                    }
                    sq = emit_pvr_vtx_packed(sq, cmd, v->x, v->y, v->ooz, tu,
                                             tv, c, 0U);
                } else {
                    sq =
                        emit_pvr_vtx_intens(sq, cmd, v->x, v->y, v->ooz, tu, tv,
                                            v->intensity, v->intensity - 1.0F);
                }
            }
            _nj_draw_polygon_ += len;
            continue;
        }

        /* Stream visible runs (0 < ooz <= 1); clip triangles crossing z = 1. */
        const EasyVertex *va = &vbuf[(uint16_t)plist[0]];
        float u0 = textured ? (float)plist[1] * uv_scale : 0.0F;
        float v0 = textured ? (float)plist[2] * uv_scale : 0.0F;
        plist += stride;

        const EasyVertex *vb = &vbuf[(uint16_t)plist[0]];
        float u1 = textured ? (float)plist[1] * uv_scale : 0.0F;
        float v1 = textured ? (float)plist[2] * uv_scale : 0.0F;
        plist += stride;

        int run_len = 0;
        for (int k = 2; k < len; ++k) {
            const EasyVertex *vc = &vbuf[(uint16_t)plist[0]];
            float u2 = textured ? (float)plist[1] * uv_scale : 0.0F;
            float v2 = textured ? (float)plist[2] * uv_scale : 0.0F;
            plist += stride + user_skip;

            bool a_ok = (va->ooz > 0.0F && va->ooz <= 1.0F);
            bool b_ok = (vb->ooz > 0.0F && vb->ooz <= 1.0F);
            bool c_ok = (vc->ooz > 0.0F && vc->ooz <= 1.0F);

            if (a_ok && b_ok && c_ok) {
                if (run_len == 0) {
                    if (is_d8) {
                        uint32_t ca =
                            (d8_alpha_scale < 0.999F)
                                ? fade_argb_alpha(va->color, d8_alpha_scale)
                                : va->color;
                        sq =
                            emit_pvr_vtx_packed(sq, SHINE_PVR_VERTEX, va->x,
                                                va->y, va->ooz, u0, v0, ca, 0U);
                    } else {
                        sq = emit_pvr_vtx_intens(
                            sq, SHINE_PVR_VERTEX, va->x, va->y, va->ooz, u0, v0,
                            va->intensity, va->intensity - 1.0F);
                    }
                    ++run_len;
                }
                if (is_d8) {
                    uint32_t cb =
                        (d8_alpha_scale < 0.999F)
                            ? fade_argb_alpha(vb->color, d8_alpha_scale)
                            : vb->color;
                    sq = emit_pvr_vtx_packed(sq, SHINE_PVR_VERTEX, vb->x, vb->y,
                                             vb->ooz, u1, v1, cb, 0U);
                } else {
                    sq = emit_pvr_vtx_intens(sq, SHINE_PVR_VERTEX, vb->x, vb->y,
                                             vb->ooz, u1, v1, vb->intensity,
                                             vb->intensity - 1.0F);
                }
                ++run_len;
            } else {
                if (run_len > 0) {
                    if (is_d8) {
                        uint32_t cb =
                            (d8_alpha_scale < 0.999F)
                                ? fade_argb_alpha(vb->color, d8_alpha_scale)
                                : vb->color;
                        sq =
                            emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                                vb->ooz, u1, v1, cb, 0U);
                    } else {
                        sq = emit_pvr_vtx_intens(
                            sq, SHINE_PVR_EOL, vb->x, vb->y, vb->ooz, u1, v1,
                            vb->intensity, vb->intensity - 1.0F);
                    }
                    _nj_draw_polygon_ += run_len + 1;
                    run_len = 0;
                }
                if (allow_near_clip && (a_ok || b_ok || c_ok)) {
                    const EasyVertex *ev[3] = {va, vb, vc};
                    float tu[3] = {u0, u1, u2};
                    float tv[3] = {v0, v1, v2};
                    NearClipVtx tri[3];
                    for (int m = 0; m < 3; ++m) {
                        float vz =
                            (ev[m]->ooz != 0.0F) ? (1.0F / ev[m]->ooz) : 0.0F;
                        tri[m].x = ev[m]->x;
                        tri[m].y = ev[m]->y;
                        tri[m].ooz = ev[m]->ooz;
                        tri[m].vz = vz;
                        tri[m].vx = (ev[m]->x - cx) * vz * inv_sx;
                        tri[m].vy = (ev[m]->y - cy) * vz * inv_sy;
                        tri[m].u = tu[m];
                        tri[m].v = tv[m];
                        if (is_d8) {
                            tri[m].argb = (d8_alpha_scale < 0.999F)
                                              ? fade_argb_alpha(ev[m]->color,
                                                                d8_alpha_scale)
                                              : ev[m]->color;
                            tri[m].oargb = 0U;
                        } else {
                            tri[m].base_i = ev[m]->intensity;
                            tri[m].off_i = ev[m]->intensity - 1.0F;
                        }
                    }
                    sq = emit_near_clipped_tri(tri, 1.0F, false, !is_d8, stream,
                                               sq);
                }
            }

            va = vb;
            u0 = u1;
            v0 = v1;
            vb = vc;
            u1 = u2;
            v1 = v2;
        }
        if (run_len > 0) {
            if (is_d8) {
                uint32_t cb = (d8_alpha_scale < 0.999F)
                                  ? fade_argb_alpha(vb->color, d8_alpha_scale)
                                  : vb->color;
                sq = emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                         vb->ooz, u1, v1, cb, 0U);
            } else {
                sq = emit_pvr_vtx_intens(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                         vb->ooz, u1, v1, vb->intensity,
                                         vb->intensity - 1.0F);
            }
            _nj_draw_polygon_ += run_len + 1;
        }
    }
    return sq;
}

#if SHINE_SCENERY && MODEL_RUNS
/* A standalone transform can still draw a strip using a previous
 * joint's points. Only elide geometry if every run names local points.
 * Keep material and texture side effects in the normal list walk. */
static inline bool only_local_points(const ModelRun *run)
{
    for (;;) {
        unsigned mode = model_op(run++)->mode;
        if (!(mode & RUN_LOCAL)) {
            return false;
        }
        if (mode & RUN_LAST) {
            return true;
        }
    }
}

/* A point behind the camera projects onto the opposite side. Test the
 * signed distance before perspective division, using the exact depth
 * reconstructed by easy_emit_strips. A separating plane then excludes
 * every edge intersection at z = 1 as well as every original point. */
static __attribute__((noinline)) bool
hidden_crossing_model(const EasyVertex *points, unsigned count,
                      const ModelRun *program)
{
    if (_nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F ||
        _nj_screen_.cx != 320.0F || _nj_screen_.cy != 240.0F) {
        return false;
    }
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    if (!(sx >= 1.0F && sy >= 1.0F && sx <= 65536.0F && sy <= 65536.0F)) {
        return false;
    }
    unsigned k = 0;
    while (k < count && !(points[k].ooz > 0 && points[k].ooz <= 1)) {
        ++k;
    }
    if (k == count) {
        return false;
    }
    float x = points[k].x - 320.0F, y = points[k].y - 240.0F;
    bool horizontal = shz_fabsf(x) - 320.0F > shz_fabsf(y) - 240.0F;
    float sign = (horizontal ? x : y) < 0.0F ? -1.0F : 1.0F;
    float edge = sign < 0 ? 0.0F : (horizontal ? 640.0F : 480.0F);
    for (unsigned i = 0; i < count; ++i) {
        float inv = points[i].ooz;
        float pos = horizontal ? points[i].x : points[i].y;
        float other = horizontal ? points[i].y : points[i].x;
        if (inv == 0.0F || !(shz_fabsf(other) < 0x1p31F) ||
            !shine_near_separated(sign * (pos - edge), 1.0F / inv)) {
            return false;
        }
    }
    return only_local_points(program);
}

/* Test the actual projection, including the last vertex of an odd pair. */
static inline float projected_coordinate(const uint8_t *xy, unsigned axis)
{
    return *(const float *)(const void *)(xy + axis * sizeof(float));
}

static __attribute__((noinline)) bool hidden_local_model(const ModelRun *run)
{
    const uint8_t *source = (const uint8_t *)s_cnk_tm.xy_first;
    float x = projected_coordinate(source, 0),
          y = projected_coordinate(source, 1);
    unsigned index = 0;
    float bound;
    if (x < -4.0F) {
        bound = -4.0F;
    } else if (x > 644.0F) {
        bound = 644.0F;
    } else if (y < -4.0F) {
        bound = -4.0F;
        index = 1;
    } else if (y > 484.0F) {
        bound = 484.0F;
        index = 1;
    } else {
        return false;
    }
    if (_nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F) {
        return false;
    }
    /* Magnitudes increase with the bit pattern on each side of zero.
     * One unsigned range test checks direction, the four-pixel guard
     * and the safe coordinate range, including nonfinite values. */
    uint32_t first = f2u_bits(bound) + 1U;
    uint32_t end = f2u_bits(32000.0F) | (first & 0x80000000U);
    unsigned count = s_cnk_tm.count;
    for (;;) {
        if (f2u_bits(projected_coordinate(source, index)) - first >=
                end - first ||
            (f2u_bits(projected_coordinate(source, index ^ 1U)) << 1) >=
                (f2u_bits(32000.0F) << 1)) {
            return false;
        }
        if (!--count) {
            break;
        }
        source += s_cnk_tm.byte_stride;
    }
    return only_local_points(run);
}
#endif

static void easy_draw_plist(Sint16 *words, Int vtype, Int clipnum,
                            const EasyVertex *vbuf, const ModelRun *program)
{
    static const MaterialTarget target = {(NJS_ARGB *)s_easy.diffuse, NULL,
                                          (NJS_ARGB *)s_easy.specular, true};
#if SHINE_SCENERY && MODEL_RUNS
    if (program && s_cnk_tm.valid && hidden_local_model(program)) {
        clipnum = s_cnk_clip_vtx;
    }
#endif
    ModelCursor cursor;
    start_model(&cursor, words, program);
    while (cursor.next) {
        const ModelRun *run = cursor.run;
        const ModelOp *op = model_op(run);
        Sint16 *strip = begin_run(&cursor, op, &target);
        if (!strip) {
            return;
        }
        Sint16 head = strip[0];
        Sint16 type = op ? CNK_CS + (op->mode & RUN_FORMAT) : head & 255;
        unsigned size = (Uint16)strip[1];
        unsigned info = (Uint16)strip[2];
        Sint16 *plist = strip + 3;
        if (clipnum < s_cnk_clip_vtx &&
            (type == CNK_CS_UVN || type == CNK_CS_UVH || type == CNK_CS)) {
            Uint32 h = (Uint16)head;
            if (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) {
                h &= _nj_constant_attr_and_;
                h |= _nj_constant_attr_or_;
            }
            Int flags = (Int)((Sint16)h >> 8);
            bool trans = (flags & STRIP_USE_ALPHA) != 0;
            bool textured = (type != CNK_CS);
            bool is_d8 = (vtype == CNK_CV_D8);
            bool use_offset =
                textured && !is_d8 && !(flags & STRIP_IGNORE_SPECULAR);

            Float face_col[4];
            if (textured) {
                face_col[0] = trans ? s_easy.diffuse[0] : 1.0F;
                face_col[1] = s_easy.lcolor.r;
                face_col[2] = s_easy.lcolor.g;
                face_col[3] = s_easy.lcolor.b;
            } else {
                face_col[0] = s_easy.diffuse[0];
                face_col[1] = s_easy.diffuse[1] * s_easy.lcolor.r;
                face_col[2] = s_easy.diffuse[2] * s_easy.lcolor.g;
                face_col[3] = s_easy.diffuse[3] * s_easy.lcolor.b;
            }

            uint32_t est = run_bound(run, op, size, info, textured ? 3U : 1U,
                                     clipnum ? 4U : 0U, clipnum ? 0U : 1U,
                                     use_offset ? 2U : 1U);
            ShineHwList req =
                trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
            ShineSqStream *stream;
            ShineHwList actual;
            stream = ninja_model_stream(req, est, &actual);
            if (stream) {
                CnkPolyHeaderCfg cfg = {
                    .trans = (actual != SHINE_HW_LIST_OPAQUE_POLY),
                    .textured = textured,
                    .gouraud = !(flags & STRIP_FLAT_SHADE),
                    .offset = use_offset,
                    .color_fmt = is_d8 ? CNK_COLOR_PACKED : CNK_COLOR_INTENSITY,
                    .face_color = face_col,
                    .offset_color = s_easy.specular,
                };
                uint32_t words[4];
                build_cnk_poly_words(&cfg, actual, words);
                if (actual == SHINE_HW_LIST_TRANS_POLY &&
                    (words[0] & PVR_PCW_SHADOW) != 0U && !s_receiver.active) {
                    cover_cnk_tm_run(op);
                }
                uint32_t *sq = shine_sq_prepare(stream);
                sq = emit_cnk_header_words(sq, words, &cfg);
                float uv_scale =
                    (type == CNK_CS_UVN) ? (1.0F / 256.0F) : (1.0F / 1024.0F);
                if (op && !clipnum && !is_d8) {
                    sq =
                        shine_sq_emit_lit_strips(sq, (const float *)vbuf, plist,
                                                 info, textured, uv_scale);
                    _nj_calc_polygon_ += op->extra + run->corners;
                    _nj_draw_polygon_ += op->extra + run->corners;
                } else {
                    sq = easy_emit_strips(plist, vbuf, (uint32_t)info, stream,
                                          sq, uv_scale, textured, is_d8,
                                          trans ? s_easy.diffuse[0] : 1.0F,
                                          clipnum != 0);
                }
                cnk_sq_finish(stream, sq);
            }
        }
    }
}

#if SHINE_SCENERY
#include "shine_crowds.inc"

const CrowdBody *crowd_model(unsigned bank, unsigned slot, const void *motion,
                             unsigned frames, unsigned *clip_index)
{
#if CROWD_CLIP_SLOTS
    if (bank < 4 && slot < 59) {
        uintptr_t delta = (uintptr_t)motion - crowd_clip_base[bank];
        unsigned index = delta >> CROWD_CLIP_SHIFT;
        if (index < CROWD_CLIP_SLOTS) {
            const CrowdClip *clip = crowd_clips + index;
            const CrowdBody *body = crowd_models[bank][slot];
            if (body && body->depth && body->joint_count == clip->joints &&
                clip->words * 4U == delta && clip->frames == frames) {
                *clip_index = clip->index;
                return body;
            }
        }
    }
#else
    (void)bank;
    (void)slot;
    (void)motion;
    (void)frames;
    (void)clip_index;
#endif
    return NULL;
}

/* The Easy walker can reuse a vertex slot several times within one body.
 * Its compiled corners name dense points in joint order. Do not submit any
 * packets until every joint is present and clear of the near plane. */
static struct {
    const CrowdBody *body;
    const CrowdJoint *next, *end;
    uint16_t count;
    bool failed;
    ShineProjection screen;
    _Alignas(32) float points[4 * SHINE_BLOCK_VERTICES];
} crowd;

/* Keep the strip cursor open while the motion walker poses the next
 * joint. Only the compiler's paint boundaries may change the context
 * during this walk. No other submitter runs between these calls. */
static _Alignas(32) struct {
    const CrowdSurface *surface;
    const CrowdRun *run;
    ShineSqStream *stream;
    uint32_t *sq;
    ShineHwList list;
    bool fade;
} crowd_cel;

bool begin_crowd_cel(const CrowdBody *body)
{
    const unsigned full = NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW;
    const unsigned fade =
        full | NJD_CONTROL_3D_OFFSET_MATERIAL | CTRL3D_CNK_CONSTANT_ATTR;
    if (!body || !body->surfaces || s_receiver.body || s_receiver.active ||
        cnk_vbuf_capacity(sizeof(ToonVertex)) < SHINE_BLOCK_VERTICES ||
        (_nj_control_3d_flag_ != full &&
         (_nj_control_3d_flag_ != fade || _nj_constant_attr_and_ != ~0U ||
          _nj_constant_attr_or_ != (STRIP_USE_ALPHA << 8)))) {
        return false;
    }
    begin_toon_draw();
    crowd_cel.fade = _nj_control_3d_flag_ == fade;
    crowd_cel.surface = body->surfaces;
    crowd_cel.run = body->runs;
    crowd_cel.stream = NULL;
    return true;
}

void end_crowd_cel(void)
{
    if (crowd_cel.stream) {
        close_toon_strip(crowd_cel.stream, crowd_cel.sq);
        crowd_cel.stream = NULL;
    }
}

static void set_crowd_paint(const CrowdPaint *paint)
{
    end_crowd_cel();
    if (paint->texture) {
        bind_cnk_texture(paint->texture - 1U, paint->sampling);
    }
    KMVERTEXCONTEXT *ctx = _nj_current_ctx_;
    ctx->TSPPARAMBUFFER =
        (ctx->TSPPARAMBUFFER & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
        paint->blend;
    if (crowd_cel.fade) {
        s_toon_diffuse[0] = paint->diffuse[0] + _nj_constant_material_.a;
        s_toon_diffuse[1] = paint->diffuse[1] + _nj_constant_material_.r;
        s_toon_diffuse[2] = paint->diffuse[2] + _nj_constant_material_.g;
        s_toon_diffuse[3] = paint->diffuse[3] + _nj_constant_material_.b;
    } else {
        __builtin_memcpy(s_toon_diffuse, paint->diffuse,
                         sizeof(s_toon_diffuse));
    }
}

void draw_crowd_cel_joint(const CrowdJoint *joint)
{
    ToonVertex *vertices = (ToonVertex *)(void *)_nj_vertex_buf_;
    if (!joint->start) {
        s_cnk_clip_num = s_cnk_clip_vtx = 0;
    }
    Int count = joint->count;
    s_cnk_clip_num += transform_toon_vertices_lit(
        (const Float *)joint->source + 2, vertices + joint->start, count);
    s_cnk_clip_vtx += count;
    _nj_calc_vertex_ += count;

    bool single = !joint->start && !s_cnk_clip_num;
    bool hidden = single &&
                  main_view_offscreen(vertices[0].sx, vertices[0].sy,
                                      vertices[0].sx, vertices[0].sy) &&
                  hidden_toon_chunk(vertices, count);
    if (ninja_tm_tracking_needed()) {
        prepare_cnk_tm_model(&vertices[0].sx, (unsigned)count,
                             sizeof(ToonVertex), single);
    }
    const CrowdSurface *surface;
    do {
        surface = crowd_cel.surface++;
        if (surface->flags & CROWD_NEW_PAINT) {
            set_crowd_paint(crowd_cel.run++->paint);
        }
        bool local = (surface->flags & CROWD_LOCAL) != 0;
        if ((local && hidden) || s_cnk_clip_num == s_cnk_clip_vtx) {
            continue;
        }
        const CrowdRun *run = crowd_cel.run - 1;
        bool textured = run->paint->textured != 0;
        if (!crowd_cel.stream) {
            /* The first visible joint determines the baked shadow. */
            pack_toon_strip_colors(0);
            if (!open_toon_strip(crowd_cel.fade ? STRIP_USE_ALPHA : 0, textured,
                                 surface->strips, s_toon_promote != 0,
                                 run->triangles, &crowd_cel.stream,
                                 &crowd_cel.list, &crowd_cel.sq)) {
                continue;
            }
        }
        if (crowd_cel.list == SHINE_HW_LIST_TRANS_POLY &&
            ninja_tm_tracking_needed()) {
            if (!local) {
                ninja_mark_tm_all_tiles();
            } else if (s_toon_hdr_cache.words[0] & PVR_PCW_SHADOW) {
                cover_current_cnk_tm_model();
            }
        }
        const Sint16 *list = (const Sint16 *)joint->source + surface->words;
        float scale = (surface->flags & CROWD_UVN) ? 1.0F / 256 : 1.0F / 1024;
        crowd_cel.sq = draw_toon_strips(list, vertices, surface->strips,
                                        crowd_cel.stream, crowd_cel.sq, scale,
                                        textured, true, s_cnk_clip_num != 0);
    } while (!(surface->flags & CROWD_END_JOINT));
}

bool begin_crowd_pose(const CrowdBody *body, const void *model)
{
    const unsigned control = NJD_CONTROL_3D_NO_CLIP_CHECK |
                             NJD_CONTROL_3D_OFFSET_MATERIAL |
                             NJD_CONTROL_3D_SHADOW | CTRL3D_CNK_CONSTANT_ATTR;
    if (!body || body->model != model || crowd.body || s_receiver.active ||
        _nj_control_3d_flag_ != control || _nj_constant_attr_and_ != ~0U ||
        _nj_constant_attr_or_ != (STRIP_USE_ALPHA << 8)) {
        return false;
    }
    crowd.body = body;
    crowd.next = body->joints;
    crowd.end = body->joints + body->joint_count;
    crowd.count = 0;
    crowd.failed = false;
    crowd.screen = (ShineProjection){_nj_screen_.dist * _nj_scr_aspect_x_,
                                     _nj_screen_.dist * _nj_scr_aspect_y_,
                                     _nj_screen_.cx, _nj_screen_.cy};
    return true;
}

static inline void set_easy_crowd_diffuse(const CrowdPaint *paint)
{
    s_easy.diffuse[0] = paint->diffuse[0] + _nj_constant_material_.a;
    s_easy.diffuse[1] = paint->diffuse[1] + _nj_constant_material_.r;
    s_easy.diffuse[2] = paint->diffuse[2] + _nj_constant_material_.g;
    s_easy.diffuse[3] = paint->diffuse[3] + _nj_constant_material_.b;
}

/* The motion compiler encloses every joint at both sampling phases. Use
 * the live actor matrix, including scale, once before starting the walk.
 * Keep near crossings on the regular path so clipping and fallback agree. */
bool cull_crowd_pose(const CrowdBody *body, unsigned clip_index, bool easy)
{
    const ShineProjection *view = easy ? &crowd.screen : &s_toon_light.screen;
    if (!body->bounds || _nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F ||
        view->cx != 320.0F || view->cy != 240.0F) {
        return false;
    }
    const CrowdBounds *box = body->bounds + clip_index;
    float height = (box->above - box->below) * 0.125F;
    shz_vec3_t p = shz_xmtrx_transform_point3(shz_vec3_init(0, height, 0));
    float sx = view->scale_x, sy = view->scale_y;
    /* shine_box_intersects adds another pixel to these limits. */
    if (p.z <= 2.0F || (shz_fabsf(p.x * sx) <= 322.0F * p.z &&
                        shz_fabsf(p.y * sy) <= 242.0F * p.z)) {
        return false;
    }
    float half = (box->above + box->below) * 0.125F;
    shz_vec3_t x =
        shz_xmtrx_transform_vec3(shz_vec3_init(box->x * 0.25F, 0, 0));
    shz_vec3_t y = shz_xmtrx_transform_vec3(shz_vec3_init(0, half, 0));
    shz_vec3_t z =
        shz_xmtrx_transform_vec3(shz_vec3_init(0, 0, box->z * 0.25F));
    if (p.z <= 2.0F + shz_fabsf(x.z) + shz_fabsf(y.z) + shz_fabsf(z.z) ||
        shine_box_intersects(p, x, y, z, sx, sy, 322.0F, 242.0F, 32000.0F)) {
        return false;
    }

    /* Raw lists can inherit the final binding, blend and diffuse. Each
     * compiled paint includes any texture inherited from an earlier run. */
    const CrowdPaint *paint = body->runs[body->run_count - 1].paint;
    if (easy) {
        crowd.body = NULL;
        if (paint->texture) {
            bind_cnk_texture(paint->texture - 1U, paint->sampling);
        }
        KMVERTEXCONTEXT *ctx = _nj_current_ctx_;
        ctx->TSPPARAMBUFFER =
            (ctx->TSPPARAMBUFFER & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
            paint->blend;
        set_easy_crowd_diffuse(paint);
        s_easy.vtype = CNK_CV_VN;
    } else {
        set_crowd_paint(paint);
    }
    s_cnk_clip_vtx = easy ? body->clip_count : body->cel_clip_count;
    s_cnk_clip_num = 0;
    return true;
}

void project_crowd_joint(const CrowdJoint *joint)
{
    if (crowd.failed || !crowd.body || crowd.next != joint ||
        joint == crowd.end ||
        joint->count > SHINE_BLOCK_VERTICES - crowd.count) {
        crowd.failed = true;
        return;
    }
    ++crowd.next;
    shz_vec4_t light =
        shine_model_light(shz_vec3_init(s_easy.lx, s_easy.ly, s_easy.lz),
                          s_easy.scale, s_easy.ambient);
    crowd.failed = shine_project_lit(&crowd.screen, light,
                                     (const float *)joint->source + 2,
                                     crowd.points + 4U * crowd.count,
                                     joint->count, 1.0F) != 0;
    crowd.count += joint->count;
}

bool end_crowd_pose(void)
{
    const CrowdBody *body = crowd.body;
    crowd.body = NULL;
    if (!body || crowd.failed || crowd.next != crowd.end) {
        return false;
    }

    /* One intensity header per run. The accepted flags exclude offset color,
     * punch-through and flat shading. Keep fade and texture binding live. */
    ShineSqStream *stream;
    ShineHwList actual;
    stream = ninja_model_stream(SHINE_HW_LIST_TRANS_POLY,
                                (uint32_t)body->corner_count + body->run_count,
                                &actual);
    if (!stream) {
        return true; /* A failed reservation already rejected the scene. */
    }
    if (ninja_tm_tracking_needed()) {
        prepare_cnk_tm_model(crowd.points, crowd.count, 4U * sizeof(float),
                             true);
        cover_current_cnk_tm_model();
    }
    uint32_t *sq = shine_sq_prepare(stream);
    /* begin_crowd_pose admits exactly one control mode. Keep the context,
     * light and per-actor fade live. Each paint occupies one aligned line. */
    _Static_assert(sizeof(CrowdPaint) == 32, "baked paint cache line");
    KMVERTEXCONTEXT *ctx = _nj_current_ctx_;
    uint32_t pcw =
        (ctx->GLOBALPARAMBUFFER &
         (PVR_PCW_CLIP_MASK | PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) |
        PVR_PCW_POLYGON | ((uint32_t)actual << PVR_PCW_LIST_SHIFT) |
        (CNK_COLOR_INTENSITY << PVR_PCW_COLOR_SHIFT) | PVR_PCW_GOURAUD |
        PVR_PCW_SHADOW;
    if (!ninja_cheap_shadow_enabled()) {
        pcw |= PVR_PCW_VOLUMES;
    }
    uint32_t isp =
        (ctx->ISPPARAMBUFFER & (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK |
                                PVR_ISP_ZWRITE_DIS | PVR_ISP_D_EXACT)) |
        PVR_ISP_GOURAUD;
    const ShineLitSample *corner = body->corners;
    const CrowdPaint *paint = NULL;
    for (unsigned i = 0; i < body->run_count; ++i) {
        const CrowdRun *run = body->runs + i;
        paint = run->paint;
        if (paint->texture) {
            bind_cnk_texture(paint->texture - 1U, paint->sampling);
        }
        uint32_t tsp =
            (ctx->TSPPARAMBUFFER & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
            paint->blend;
        ctx->TSPPARAMBUFFER = tsp;
        float alpha = paint->diffuse[0] + _nj_constant_material_.a;
        if (paint->textured) {
            sq = shine_sq_emit_intensity_header(
                sq, pcw | PVR_PCW_TEXTURE, isp | PVR_ISP_TEXTURE,
                tsp | PVR_TSP_ALPHA, ctx->TexturePARAMBUFFER, alpha,
                s_easy.lcolor.r, s_easy.lcolor.g, s_easy.lcolor.b);
        } else {
            sq = shine_sq_emit_intensity_header(
                sq, pcw, isp, (tsp & ~PVR_TSP_IGNORE_ALPHA) | PVR_TSP_ALPHA, 0,
                alpha,
                (paint->diffuse[1] + _nj_constant_material_.r) *
                    s_easy.lcolor.r,
                (paint->diffuse[2] + _nj_constant_material_.g) *
                    s_easy.lcolor.g,
                (paint->diffuse[3] + _nj_constant_material_.b) *
                    s_easy.lcolor.b);
        }
        sq = shine_sq_emit_lit_samples(sq, crowd.points, corner, run->count);
        corner += run->count;
    }
    if (paint) {
        set_easy_crowd_diffuse(paint);
    }
    _nj_calc_vertex_ += crowd.count;
    _nj_calc_polygon_ += body->corner_count;
    _nj_draw_polygon_ += body->corner_count;
    s_easy.vtype = CNK_CV_VN;
    s_cnk_clip_vtx = body->clip_count;
    s_cnk_clip_num = 0;
    stream->sq = sq;
    return true;
}
#endif

Int _njCnkEasyDrawModel(void *raw_model)
{
    CnkModel *model = (CnkModel *)raw_model;
    if (!model) {
        return 0;
    }
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F) {
        if (njCnkModelClip(model) ||
            scene_wall_hides_sphere(model->center.x, model->center.y,
                                    model->center.z, model->r)) {
            return -1;
        }
    }

    EasyVertex *vbuf = (EasyVertex *)(void *)_nj_vertex_buf_;
    uint32_t vcap = cnk_vbuf_capacity(sizeof(EasyVertex));

    Int vtype = s_easy.vtype;
    if (model->vlist) {
        vtype = easy_transform_vlist((const Sint16 *)model->vlist, vbuf, vcap);
        if (vtype < 0) {
            return 0;
        }
        s_easy.vtype = vtype;
    }
    if (model->plist) {
        const ModelRun *program = model_program(model);
        unsigned single_cnt = single_surface_count(model, program);
        prepare_cnk_tm_model(
            &vbuf[0].x, (uint32_t)s_cnk_clip_vtx, (uint32_t)sizeof(EasyVertex),
            single_cnt > 0U && s_cnk_clip_num == 0 && s_cnk_clip_vtx > 0);
        Int clipnum = s_cnk_clip_num;
#if SHINE_SCENERY && MODEL_RUNS
        if (SHZ_UNLIKELY(clipnum > 0) && program && clipnum < s_cnk_clip_vtx &&
            single_cnt == (unsigned)s_cnk_clip_vtx &&
            hidden_crossing_model(vbuf, single_cnt, program)) {
            clipnum = s_cnk_clip_vtx;
        }
#endif
        easy_draw_plist(model->plist, vtype, clipnum, vbuf, program);
    }
    return 0;
}

static void easy_draw_object_tree(CnkObject *object)
{
    while (object) {
        Uint32 flags = object->evalflags;
        if ((flags & EVAL_UNIT_TRANSFORM) == EVAL_UNIT_TRANSFORM) {
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = _njCnkEasyDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    easy_draw_object_tree(object->child);
                }
            }
        } else {
            njPushMatrixEx();
            if (!(flags & NJD_EVAL_UNIT_POS)) {
                njTranslateEx((NJS_VECTOR *)object->pos);
            }
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                njRotateEx(object->ang, (Sint32)(flags & NJD_EVAL_ZXY_ANG));
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) {
                njScaleEx((NJS_VECTOR *)object->scl);
            }
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = _njCnkEasyDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    easy_draw_object_tree(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void njCnkEasyDrawModel(void *model)
{
    ninja_ensure_ta_ready();
    _njCnkEasyDrawModel(model);
    ninja_flush_stream();
}

void njCnkEasyDrawObject(void *object)
{
    ninja_ensure_ta_ready();
    SHZ_PREFETCH(object);
    easy_draw_object_tree((CnkObject *)object);
    ninja_flush_stream();
}

/* =========================================================================
 * PART 4: SIMPLE CHUNK & GRAFFITI TARGET RENDERER (`njCnkSimple*`)
 * ========================================================================= */

static struct {
    Float lx, ly, lz;
    Float scale, ambient;
    NJS_ARGB lcolor;
    Float diffuse[4];
    Float specular[4];
    Int intensity_mode;
} s_simple = {
    .lx = 0.0F,
    .ly = 0.0F,
    .lz = -1.0F,
    .scale = -1.0F,
    .ambient = 0.0F,
    .lcolor = {1.0F, 1.0F, 1.0F, 1.0F},
    .diffuse = {1.0F, 1.0F, 1.0F, 1.0F},
    .specular = {0.0F, 0.0F, 0.0F, 0.0F},
    .intensity_mode = 1,
};

void njCnkSetSimpleLight(Float x, Float y, Float z)
{
    s_simple.lx = x;
    s_simple.ly = y;
    s_simple.lz = z;
}

void njCnkSetSimpleLightIntensity(Float inten, Float ambient)
{
    s_simple.scale = -inten;
    s_simple.ambient = ambient;
}

void njCnkSetSimpleLightColor(Float r, Float g, Float b)
{
    s_simple.lcolor.r = r;
    s_simple.lcolor.g = g;
    s_simple.lcolor.b = b;
}

static inline float pow17f(float x)
{
    float x2 = x * x;
    float x4 = x2 * x2;
    float x8 = x4 * x4;
    float x16 = x8 * x8;
    return x16 * x;
}

static inline uint32_t unpack_argb4444(uint16_t c)
{
    uint32_t a = ((uint32_t)(c >> 12) & 0xfU) * 0x11U;
    uint32_t r = ((uint32_t)(c >> 8) & 0xfU) * 0x11U;
    uint32_t g = ((uint32_t)(c >> 4) & 0xfU) * 0x11U;
    uint32_t b = ((uint32_t)c & 0xfU) * 0x11U;
    return (a << 24) | (r << 16) | (g << 8) | b;
}

static inline uint32_t unpack_rgb565(uint16_t c)
{
    uint32_t r = ((uint32_t)(c >> 11) & 0x1fU);
    uint32_t g = ((uint32_t)(c >> 5) & 0x3fU);
    uint32_t b = ((uint32_t)c & 0x1fU);
    r = (r << 3) | (r >> 2);
    g = (g << 2) | (g >> 4);
    b = (b << 3) | (b >> 2);
    return 0xff000000U | (r << 16) | (g << 8) | b;
}

static bool simple_transform_vlist(const Sint16 *data, SimpleVertex *vbuf,
                                   uint32_t cap)
{
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;
    shz_vec3_t view_light = shz_vec3_init(s_simple.lx * s_simple.scale,
                                          s_simple.ly * s_simple.scale,
                                          s_simple.lz * s_simple.scale);

    Int head;
    while ((head = *data++) != CNK_CE) {
        Int size = (Uint16)*data++;
        uint32_t offset = (Uint16)*data++;
        uint32_t count = (Uint16)*data++;
        Int type = head & ~VCHUNK_CONTINUED;
        uint32_t kind = (uint32_t)type & 0xffU;
        uint32_t stride = cnk_vkind_words(kind);
        if (!vbuf || size < 1 || stride == 0U || offset > cap ||
            count > cap - offset || (uint32_t)(size - 1) < count * stride) {
            return false;
        }
        if (!(head & VCHUNK_CONTINUED)) {
            s_cnk_clip_num = 0;
            s_cnk_clip_vtx = 0;
        }
        s_simple.intensity_mode =
            (kind != CNK_CV_D8 && kind != CNK_CV_VN_D8 &&
             kind != CNK_CV_VNX_D8 && kind != CNK_CV_S5 && kind != CNK_CV_S4 &&
             kind != CNK_CV_VN_S5 && kind != CNK_CV_VN_S4)
                ? 1
                : 0;

        SimpleVertex *dst = vbuf + offset;
        const bool alloc_lines = cnk_p1_cache_aligned(dst);
        const uint32_t *src = (const uint32_t *)data;
        Int clipped = 0;
        _nj_calc_vertex_ += (Int)count;

        if (kind == CNK_CV_VN) {
            const ShineProjection view = {sx, sy, cx, cy};
            clipped = (Int)shine_project_gloss(
                &view, view_light, (const float *)src, dst, count, -1.0e6F);
        } else if (kind == CNK_CV) {
            for (uint32_t i = 0U; i < count; ++i, src += 3) {
                SHZ_PREFETCH(src + 9);
                shz_vec3_t v =
                    shz_xmtrx_transform_point3(shine_load3((const float *)src));
                float ooz = (v.z != 0.0F) ? (1.0F / v.z) : -1.0e6F;
                if (alloc_lines) {
                    shz_dcache_alloc_line(&dst[i]);
                }
                clipped += !(v.z > 1.0F);
                dst[i].z = v.z;
                dst[i].x = v.x * sx * ooz + cx;
                dst[i].y = v.y * sy * ooz + cy;
                dst[i].ooz = ooz;
                dst[i].inten = 1.0F;
                dst[i].spec = 0.0F;
                dst[i].nx = 0.0F;
                dst[i].ny = 0.0F;
            }
        } else {
            for (uint32_t i = 0U; i < count; ++i) {
                shz_vec3_t pos = shine_load3((const float *)src);
                shz_vec3_t v = shz_xmtrx_transform_point3(pos);
                float ooz = (v.z != 0.0F) ? (1.0F / v.z) : -1.0e6F;
                if (alloc_lines) {
                    shz_dcache_alloc_line(&dst[i]);
                }
                dst[i].z = v.z;
                dst[i].x = v.x * sx * ooz + cx;
                dst[i].y = v.y * sy * ooz + cy;
                dst[i].ooz = ooz;
                dst[i].nx = 0.0F;
                dst[i].ny = 0.0F;
                if (!(v.z > 1.0F)) {
                    ++clipped;
                }

                switch (kind) {
                case CNK_CV_VN_UF:
                case CNK_CV_VN_NF:
                case CNK_CV_VN_IN: {
                    shz_vec3_t nrm = shine_load3((const float *)(src + 3));
                    shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                    float inten = shz_vec3_dot(nv, view_light);
                    dst[i].inten = inten;
                    dst[i].spec = pow17f(inten);
                    dst[i].nx = nv.x;
                    dst[i].ny = nv.y;
                    src += 7;
                    break;
                }
                case CNK_CV_VN_D8: {
                    shz_vec3_t nrm = shine_load3((const float *)(src + 3));
                    shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                    float inten =
                        s_simple.ambient + shz_vec3_dot(nv, view_light);
                    if (inten < s_simple.ambient) {
                        inten = s_simple.ambient;
                    }
                    dst[i].diff_argb = modulate_argb_float(src[6], inten, 1.0F);
                    dst[i].spec_argb = 0U;
                    dst[i].nx = nv.x;
                    dst[i].ny = nv.y;
                    src += 7;
                    break;
                }
                case CNK_CV_UF:
                case CNK_CV_NF:
                case CNK_CV_SH:
                    dst[i].inten = 1.0F;
                    dst[i].spec = 0.0F;
                    src += 4;
                    break;
                case CNK_CV_D8:
                    dst[i].diff_argb = src[3];
                    dst[i].spec_argb = 0U;
                    src += 4;
                    break;
                case CNK_CV_IN:
                    dst[i].inten = u2f_bits(src[3]);
                    dst[i].spec = 0.0F;
                    src += 4;
                    break;
                case CNK_CV_VN_SH: {
                    shz_vec3_t nrm = shine_load3((const float *)(src + 4));
                    shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                    float inten = shz_vec3_dot(nv, view_light);
                    dst[i].inten = inten;
                    dst[i].spec = pow17f(inten);
                    dst[i].nx = nv.x;
                    dst[i].ny = nv.y;
                    src += 8;
                    break;
                }
                case CNK_CV_VNX:
                case CNK_CV_VNX_D8:
                case CNK_CV_VNX_UF: {
                    const Sint16 *sn = (const Sint16 *)(src + 3);
                    shz_vec3_t nrm =
                        shz_vec3_init((float)sn[0] * VNX_UNIT_SCALE,
                                      (float)sn[1] * VNX_UNIT_SCALE,
                                      (float)sn[2] * VNX_UNIT_SCALE);
                    shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                    float inten = shz_vec3_dot(nv, view_light);
                    dst[i].nx = nv.x;
                    dst[i].ny = nv.y;
                    if (kind == CNK_CV_VNX_D8) {
                        float c = s_simple.ambient + inten;
                        if (c < s_simple.ambient) {
                            c = s_simple.ambient;
                        }
                        dst[i].diff_argb = modulate_argb_float(src[5], c, 1.0F);
                        dst[i].spec_argb = 0U;
                        src += 6;
                    } else {
                        dst[i].inten = inten;
                        dst[i].spec = pow17f(inten);
                        src += (kind == CNK_CV_VNX_UF) ? 6 : 5;
                    }
                    break;
                }
                case CNK_CV_S5:
                    dst[i].diff_argb =
                        unpack_rgb565((uint16_t)(src[3] & 0xffffU));
                    dst[i].spec_argb = unpack_rgb565((uint16_t)(src[3] >> 16));
                    src += 4;
                    break;
                case CNK_CV_S4:
                    dst[i].diff_argb =
                        unpack_argb4444((uint16_t)(src[3] & 0xffffU));
                    dst[i].spec_argb = unpack_rgb565((uint16_t)(src[3] >> 16));
                    src += 4;
                    break;
                case CNK_CV_VN_S5:
                case CNK_CV_VN_S4: {
                    shz_vec3_t nrm = shine_load3((const float *)(src + 3));
                    shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                    float inten =
                        s_simple.ambient + shz_vec3_dot(nv, view_light);
                    if (inten < s_simple.ambient) {
                        inten = s_simple.ambient;
                    }
                    uint32_t base_c =
                        (kind == CNK_CV_VN_S5)
                            ? unpack_rgb565((uint16_t)(src[6] & 0xffffU))
                            : unpack_argb4444((uint16_t)(src[6] & 0xffffU));
                    dst[i].diff_argb = modulate_argb_float(base_c, inten, 1.0F);
                    dst[i].spec_argb = unpack_rgb565((uint16_t)(src[6] >> 16));
                    dst[i].nx = nv.x;
                    dst[i].ny = nv.y;
                    src += 7;
                    break;
                }
                default:
                    return false;
                }
            }
        }
        s_cnk_clip_num += clipped;
        if ((type & VCHUNK_PASS_BITS) == VCHUNK_LAST_PASS ||
            kind != CNK_CV_VN_NF) {
            s_cnk_clip_vtx += (Int)count;
        }
        data += size * 2 - 2;
    }
    return true;
}

static inline void simple_eval_shade(const SimpleVertex *v, float ambient,
                                     bool negate, float *out_base,
                                     float *out_spec)
{
    float i = negate ? (ambient - v->inten) : (ambient + v->inten);
    if (i < ambient) {
        i = ambient;
    }
    *out_base = i;
    *out_spec = negate ? -v->spec : v->spec;
}

/* Sky domes cross the eye plane every frame. Test separation using
 * signed view depth before reconstructing view positions, shading or
 * clipping. Ambiguous and extreme inputs still take the clipper. */
static __attribute__((noinline)) bool simple_outside(const SimpleVertex *a,
                                                     const SimpleVertex *b,
                                                     const SimpleVertex *c)
{
    return _nj_screen_.w == 640.0F && _nj_screen_.h == 480.0F &&
           _nj_screen_.cx == 320.0F && _nj_screen_.cy == 240.0F &&
           shine_near_triangle_outside(
               shz_vec3_init(a->x, a->y, a->z), shz_vec3_init(b->x, b->y, b->z),
               shz_vec3_init(c->x, c->y, c->z), 320.0F, 240.0F);
}

/* Preserve the original SH-4 projection round trips. The compiler peeled
 * the leading corner, scaling its offset before applying depth. Losing
 * one bit here can move the projected endpoint of a long clipped edge. */
static inline float simple_view_component(float offset, float scale,
                                          float depth, int corner)
{
    return corner ? offset * shz_opaquef(scale * depth)
                  : shz_opaquef(offset * scale) * depth;
}

static uint32_t *
simple_emit_strips(const Sint16 *plist, const SimpleVertex *vbuf, uint32_t info,
                   ShineSqStream *stream, uint32_t *sq, float ambient,
                   float uv_scale, bool has_uv_words, bool env_map,
                   bool is_intens, bool double_sided, bool clipped)
{
    uint32_t strips = info & 0x3fffU;
    uint32_t user_skip = (info >> 14) & 3U;
    uint32_t stride = has_uv_words ? 3U : 1U;
    float mirror =
        ((int32_t)_nj_control_3d_flag_ < 0) ? -1.0F : 1.0F; /* MIRROR_MODEL */

    float inv_sx = 1.0F, inv_sy = 1.0F;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;
    bool allow_near_clip =
        clipped && !(_nj_control_3d_flag_ & NJD_CONTROL_3D_DISABLE_NEAR_CLIP);
    if (allow_near_clip) {
        float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
        float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
        inv_sx = (sx != 0.0F) ? (1.0F / sx) : 1.0F;
        inv_sy = (sy != 0.0F) ? (1.0F / sy) : 1.0F;
    }

    for (uint32_t s = 0U; s < strips; ++s) {
        int raw_len = *plist++;
        float winding = (raw_len < 0) ? -mirror : mirror;
        int len = (raw_len < 0) ? -raw_len : raw_len;
        if (len < 3) {
            break;
        }
        _nj_calc_polygon_ += len;
        sq = cnk_sq_reserve(stream, sq, 8);

        if (!clipped && double_sided && !is_intens) {
            for (int k = 0; k < len; ++k) {
                const SimpleVertex *v = &vbuf[(uint16_t)plist[0]];
                float tu = has_uv_words
                               ? (float)plist[1] * uv_scale
                               : (env_map ? v->nx * 0.5F + 0.5F : 0.0F);
                float tv = has_uv_words
                               ? (float)plist[2] * uv_scale
                               : (env_map ? v->ny * 0.5F + 0.5F : 0.0F);
                plist += stride;
                if (k >= 2) {
                    plist += user_skip;
                }
                uint32_t cmd =
                    (k == len - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
                sq = emit_pvr_vtx_packed(sq, cmd, v->x, v->y, v->ooz, tu, tv,
                                         v->diff_argb, v->spec_argb);
            }
            _nj_draw_polygon_ += len;
            continue;
        }

        const SimpleVertex *va = &vbuf[(uint16_t)plist[0]];
        float u0 = has_uv_words ? (float)plist[1] * uv_scale
                                : (env_map ? va->nx * 0.5F + 0.5F : 0.0F);
        float v0 = has_uv_words ? (float)plist[2] * uv_scale
                                : (env_map ? va->ny * 0.5F + 0.5F : 0.0F);
        plist += stride;

        const SimpleVertex *vb = &vbuf[(uint16_t)plist[0]];
        float u1 = has_uv_words ? (float)plist[1] * uv_scale
                                : (env_map ? vb->nx * 0.5F + 0.5F : 0.0F);
        float v1 = has_uv_words ? (float)plist[2] * uv_scale
                                : (env_map ? vb->ny * 0.5F + 0.5F : 0.0F);
        plist += stride;

        int run_len = 0;
        bool last_back = false;

        for (int k = 2; k < len; ++k) {
            const SimpleVertex *vc = &vbuf[(uint16_t)plist[0]];
            float u2 = has_uv_words ? (float)plist[1] * uv_scale
                                    : (env_map ? vc->nx * 0.5F + 0.5F : 0.0F);
            float v2 = has_uv_words ? (float)plist[2] * uv_scale
                                    : (env_map ? vc->ny * 0.5F + 0.5F : 0.0F);
            plist += stride + user_skip;

            bool a_ok = !clipped || (va->z > 1.0F);
            bool b_ok = !clipped || (vb->z > 1.0F);
            bool c_ok = !clipped || (vc->z > 1.0F);

            if (a_ok && b_ok && c_ok) {
                float area = ((vc->x - vb->x) * (va->y - vb->y) -
                              (va->x - vb->x) * (vc->y - vb->y)) *
                             winding;
                bool back = (area >= 0.0F);
                if (!back || double_sided) {
                    if (run_len > 0 && double_sided && is_intens &&
                        back != last_back) {
                        /* Close current strip before flipping normal side! */
                        float bi, si;
                        simple_eval_shade(vb, ambient, last_back, &bi, &si);
                        sq =
                            emit_pvr_vtx_intens(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                                vb->ooz, u1, v1, bi, si);
                        _nj_draw_polygon_ += run_len + 1;
                        run_len = 0;
                    }
                    last_back = back;
                    if (run_len == 0) {
                        if (is_intens) {
                            float bi, si;
                            simple_eval_shade(va, ambient, back, &bi, &si);
                            sq = emit_pvr_vtx_intens(sq, SHINE_PVR_VERTEX,
                                                     va->x, va->y, va->ooz, u0,
                                                     v0, bi, si);
                        } else {
                            sq = emit_pvr_vtx_packed(
                                sq, SHINE_PVR_VERTEX, va->x, va->y, va->ooz, u0,
                                v0, va->diff_argb, va->spec_argb);
                        }
                        ++run_len;
                    }
                    if (is_intens) {
                        float bi, si;
                        simple_eval_shade(vb, ambient, back, &bi, &si);
                        sq =
                            emit_pvr_vtx_intens(sq, SHINE_PVR_VERTEX, vb->x,
                                                vb->y, vb->ooz, u1, v1, bi, si);
                    } else {
                        sq = emit_pvr_vtx_packed(sq, SHINE_PVR_VERTEX, vb->x,
                                                 vb->y, vb->ooz, u1, v1,
                                                 vb->diff_argb, vb->spec_argb);
                    }
                    ++run_len;
                } else if (run_len > 0) {
                    if (is_intens) {
                        float bi, si;
                        simple_eval_shade(vb, ambient, last_back, &bi, &si);
                        sq =
                            emit_pvr_vtx_intens(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                                vb->ooz, u1, v1, bi, si);
                    } else {
                        sq = emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, vb->x,
                                                 vb->y, vb->ooz, u1, v1,
                                                 vb->diff_argb, vb->spec_argb);
                    }
                    _nj_draw_polygon_ += run_len + 1;
                    run_len = 0;
                }
            } else {
                if (run_len > 0) {
                    if (is_intens) {
                        float bi, si;
                        simple_eval_shade(vb, ambient, last_back, &bi, &si);
                        sq =
                            emit_pvr_vtx_intens(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                                vb->ooz, u1, v1, bi, si);
                    } else {
                        sq = emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, vb->x,
                                                 vb->y, vb->ooz, u1, v1,
                                                 vb->diff_argb, vb->spec_argb);
                    }
                    _nj_draw_polygon_ += run_len + 1;
                    run_len = 0;
                }
                if (allow_near_clip && (a_ok || b_ok || c_ok) &&
                    !simple_outside(va, vb, vc)) {
                    const SimpleVertex *sv[3] = {va, vb, vc};
                    float tu[3] = {u0, u1, u2};
                    float tv[3] = {v0, v1, v2};
                    NearClipVtx tri[3];
                    for (int m = 0; m < 3; ++m) {
                        tri[m].x = sv[m]->x;
                        tri[m].y = sv[m]->y;
                        tri[m].ooz = sv[m]->ooz;
                        tri[m].vz = sv[m]->z;
                        tri[m].vx = simple_view_component(sv[m]->x - cx, inv_sx,
                                                          sv[m]->z, m);
                        tri[m].vy = simple_view_component(sv[m]->y - cy, inv_sy,
                                                          sv[m]->z, m);
                        tri[m].u = tu[m];
                        tri[m].v = tv[m];
                    }
                    float det =
                        (tri[2].vx *
                             (tri[1].vz * tri[0].vy - tri[1].vy * tri[0].vz) +
                         tri[2].vy *
                             (tri[1].vx * tri[0].vz - tri[1].vz * tri[0].vx) +
                         tri[2].vz *
                             (tri[1].vy * tri[0].vx - tri[1].vx * tri[0].vy)) *
                        winding;
                    bool back = (det >= 0.0F);
                    if (!back || double_sided) {
                        for (int m = 0; m < 3; ++m) {
                            if (is_intens) {
                                simple_eval_shade(sv[m], ambient, back,
                                                  &tri[m].base_i,
                                                  &tri[m].off_i);
                            } else {
                                tri[m].argb = sv[m]->diff_argb;
                                tri[m].oargb = sv[m]->spec_argb;
                            }
                        }
                        sq = emit_near_clipped_tri(tri, winding, false,
                                                   is_intens, stream, sq);
                    }
                }
            }

            winding = -winding;
            va = vb;
            u0 = u1;
            v0 = v1;
            vb = vc;
            u1 = u2;
            v1 = v2;
        }
        if (run_len > 0) {
            if (is_intens) {
                float bi, si;
                simple_eval_shade(vb, ambient, last_back, &bi, &si);
                sq = emit_pvr_vtx_intens(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                         vb->ooz, u1, v1, bi, si);
            } else {
                sq = emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, vb->x, vb->y,
                                         vb->ooz, u1, v1, vb->diff_argb,
                                         vb->spec_argb);
            }
            _nj_draw_polygon_ += run_len + 1;
        }
    }
    return sq;
}

static void simple_draw_plist(Sint16 *words, Int clipnum,
                              const SimpleVertex *vbuf, const ModelRun *program)
{
    static const MaterialTarget target = {(NJS_ARGB *)s_simple.diffuse, NULL,
                                          (NJS_ARGB *)s_simple.specular, true};
#if SHINE_SCENERY && MODEL_RUNS
    if (program && s_cnk_tm.valid && hidden_local_model(program)) {
        clipnum = s_cnk_clip_vtx;
    }
#endif
    ModelCursor cursor;
    start_model(&cursor, words, program);
    while (cursor.next) {
        const ModelRun *run = cursor.run;
        const ModelOp *op = model_op(run);
        Sint16 *strip = begin_run(&cursor, op, &target);
        if (!strip) {
            return;
        }
        Sint16 head = strip[0];
        Sint16 type = op ? CNK_CS + (op->mode & RUN_FORMAT) : head & 255;
        unsigned size = (Uint16)strip[1];
        unsigned info = (Uint16)strip[2];
        Sint16 *plist = strip + 3;
        if (clipnum < s_cnk_clip_vtx && vbuf &&
            (type == CNK_CS_UVN || type == CNK_CS_UVH || type == CNK_CS)) {
            Uint32 h = (Uint16)head;
            if (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) {
                h &= _nj_constant_attr_and_;
                h |= _nj_constant_attr_or_;
            }
            Int flags = (Int)((Sint16)h >> 8);
            float ambient =
                (flags & STRIP_IGNORE_AMBIENT) ? 0.0F : s_simple.ambient;
            if (flags & STRIP_IGNORE_LIGHT) {
                ambient = 1.0F;
            }

            bool trans = (flags & STRIP_USE_ALPHA) != 0;
            bool has_uv = (type != CNK_CS);
            bool env_map = (!has_uv && (flags & STRIP_ENV_MAP) != 0);
            bool textured = has_uv || env_map;
            bool is_intens = (s_simple.intensity_mode != 0);
            bool use_offset =
                textured && is_intens && !(flags & STRIP_IGNORE_SPECULAR);
            bool double_sided = (flags & STRIP_DOUBLE_SIDED) != 0;

            Float face_col[4];
            if (textured && (_nj_control_3d_flag_ &
                             NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL)) {
                face_col[0] = s_simple.diffuse[0];
                if (flags & STRIP_IGNORE_LIGHT) {
                    face_col[1] = 1.0F;
                    face_col[2] = 1.0F;
                    face_col[3] = 1.0F;
                } else {
                    face_col[1] = s_simple.lcolor.r;
                    face_col[2] = s_simple.lcolor.g;
                    face_col[3] = s_simple.lcolor.b;
                }
            } else {
                Int unlit_mask =
                    textured ? STRIP_IGNORE_LIGHT : STRIP_IGNORE_AMBIENT;
                face_col[0] = s_simple.diffuse[0];
                if (flags & unlit_mask) {
                    face_col[1] = s_simple.diffuse[1];
                    face_col[2] = s_simple.diffuse[2];
                    face_col[3] = s_simple.diffuse[3];
                } else {
                    face_col[1] = s_simple.diffuse[1] * s_simple.lcolor.r;
                    face_col[2] = s_simple.diffuse[2] * s_simple.lcolor.g;
                    face_col[3] = s_simple.diffuse[3] * s_simple.lcolor.b;
                }
            }

            uint32_t est =
                run_bound(run, op, size, info, has_uv ? 3U : 1U,
                          clipnum ? 4U : 3U, 0U, use_offset ? 2U : 1U);
            ShineHwList req =
                trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
            ShineSqStream *stream;
            ShineHwList actual;
            stream = ninja_model_stream(req, est, &actual);
            if (stream) {
                CnkPolyHeaderCfg cfg = {
                    .trans = (actual != SHINE_HW_LIST_OPAQUE_POLY),
                    .textured = textured,
                    .gouraud = !(flags & STRIP_FLAT_SHADE),
                    .offset = use_offset,
                    .color_fmt =
                        is_intens ? CNK_COLOR_INTENSITY : CNK_COLOR_PACKED,
                    .face_color = face_col,
                    .offset_color = s_simple.specular,
                };
                uint32_t words[4];
                build_cnk_poly_words(&cfg, actual, words);
                if (actual == SHINE_HW_LIST_TRANS_POLY &&
                    (words[0] & PVR_PCW_SHADOW) != 0U && !s_receiver.active) {
                    cover_cnk_tm_run(op);
                }
                /* Simple strips cull on CPU when single-sided; use CULLSMALL
                 * for double-sided. */
                if (double_sided) {
                    words[1] = (words[1] & ~PVR_ISP_CULL_MASK) |
                               (1U << PVR_ISP_CULL_SHIFT);
                }
                uint32_t *sq = shine_sq_prepare(stream);
                sq = emit_cnk_header_words(sq, words, &cfg);
                float uv_scale =
                    (type == CNK_CS_UVN) ? (1.0F / 256.0F) : (1.0F / 1024.0F);
                if (op && !clipnum && !textured && is_intens && !double_sided) {
                    uint32_t *start = cnk_sq_reserve(stream, sq, est);
                    float mirror =
                        (int32_t)_nj_control_3d_flag_ < 0 ? -1.0F : 1.0F;
                    sq = shine_sq_emit_gloss_strips(start, vbuf, plist, info,
                                                    ambient, mirror);
                    _nj_calc_polygon_ += op->extra + run->corners;
                    _nj_draw_polygon_ +=
                        (Int)((uintptr_t)sq - (uintptr_t)start) / 32;
                } else {
                    sq = simple_emit_strips(
                        plist, vbuf, info, stream, sq, ambient, uv_scale,
                        has_uv, env_map, is_intens, double_sided, clipnum != 0);
                }
                cnk_sq_finish(stream, sq);
            }
        }
    }
}

Int _njCnkSimpleDrawModel(void *raw_model)
{
    CnkModel *model = (CnkModel *)raw_model;
    if (!model) {
        return 0;
    }
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F) {
        if (njCnkModelClip(model) ||
            scene_wall_hides_sphere(model->center.x, model->center.y,
                                    model->center.z, model->r)) {
            return -1;
        }
    }

    SimpleVertex *vbuf = (SimpleVertex *)(void *)_nj_vertex_buf_;
    uint32_t vcap = cnk_vbuf_capacity(sizeof(SimpleVertex));

    if (model->vlist) {
        if (!simple_transform_vlist((const Sint16 *)model->vlist, vbuf, vcap)) {
            return 0;
        }
    }
    if (model->plist) {
        const ModelRun *program = model_program(model);
        unsigned single_cnt = single_surface_count(model, program);
        prepare_cnk_tm_model(&vbuf[0].x, (uint32_t)s_cnk_clip_vtx,
                             (uint32_t)sizeof(SimpleVertex),
                             single_cnt > 0U && s_cnk_clip_num == 0 &&
                                 s_cnk_clip_vtx > 0);
        simple_draw_plist(model->plist, s_cnk_clip_num, vbuf, program);
    }
    return 0;
}

#if SHINE_SCENERY
/* The split draw clears one mesh pointer at a time. Its second pass looks
 * like a raw polygon list. Keep both lists bound for a single verified
 * chunk. Only inverse Z changes before emission. Independent joints share
 * the model cursor. */
int draw_depth_joint(struct Mesh *mesh, float depth, int simple)
{
    CnkModel *model = (CnkModel *)mesh;
    unsigned count = cnk_single_vlist_count(model);
    if (!count || !depth || !_nj_vertex_buf_ || _nj_vertex_num_ <= 0 ||
        count > (unsigned)_nj_vertex_num_ ||
        (_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP)) {
        return 0;
    }
    const ModelRun *program = model_program(model);
    if (!program) {
        return 0;
    }
    ninja_ensure_ta_ready();
    if (simple) {
        SimpleVertex *v = (SimpleVertex *)(void *)_nj_vertex_buf_;
        if (!simple_transform_vlist((const Sint16 *)model->vlist, v,
                                    cnk_vbuf_capacity(sizeof(*v)))) {
            return 0;
        }
        for (unsigned i = 0; i < count; ++i) {
            v[i].ooz = -v[i].ooz / depth;
        }
        prepare_cnk_tm_model(&v->x, count, sizeof(*v), false);
        simple_draw_plist(model->plist, s_cnk_clip_num, v, program);
    } else {
        EasyVertex *v = (EasyVertex *)(void *)_nj_vertex_buf_;
        int type = easy_transform_vlist((const Sint16 *)model->vlist, v,
                                        cnk_vbuf_capacity(sizeof(*v)));
        if (type < 0) {
            return 0;
        }
        s_easy.vtype = type;
        for (unsigned i = 0; i < count; ++i) {
            v[i].ooz = -v[i].ooz / depth;
        }
        prepare_cnk_tm_model(&v->x, count, sizeof(*v), false);
        easy_draw_plist(model->plist, type, s_cnk_clip_num, v, program);
    }
    return 1;
}
#endif

static void simple_draw_object_tree(CnkObject *object)
{
    while (object) {
        Uint32 flags = object->evalflags;
        if ((flags & EVAL_UNIT_TRANSFORM) == EVAL_UNIT_TRANSFORM) {
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = _njCnkSimpleDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    simple_draw_object_tree(object->child);
                }
            }
        } else {
            njPushMatrixEx();
            if (!(flags & NJD_EVAL_UNIT_POS)) {
                njTranslateEx((NJS_VECTOR *)object->pos);
            }
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                njRotateEx(object->ang, (Sint32)(flags & NJD_EVAL_ZXY_ANG));
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) {
                njScaleEx((NJS_VECTOR *)object->scl);
            }
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = _njCnkSimpleDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    simple_draw_object_tree(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void njCnkSimpleDrawModel(void *model)
{
    ninja_ensure_ta_ready();
    _njCnkSimpleDrawModel(model);
    ninja_flush_stream();
}

void njCnkSimpleDrawObject(void *object)
{
    ninja_ensure_ta_ready();
    SHZ_PREFETCH(object);
    simple_draw_object_tree((CnkObject *)object);
    ninja_flush_stream();
}

/* Graffiti target zero-alpha strip elision (`graffiti_target_draw`). */
enum { TARGET_PAINT_ALL, TARGET_PAINT_EMPTY, TARGET_PAINT_TILE };
enum { TARGET_IMAGE_WORDS = 8, TARGET_TILE_WORDS = 23 };

static bool clear_target_strips(const Sint16 *strip, const Sint16 *end,
                                unsigned first)
{
    int strips = *strip++;
    if (!plain_strips_word(strips)) {
        return false;
    }
    while (strips--) {
        if (strip >= end) {
            return false;
        }
        int n = *strip++;
        if (n < 0) {
            n = -n;
        }
        if (n < 3 || end - strip < n * 3) {
            return false;
        }
        for (; n; --n, strip += 3) {
            if ((unsigned)(uint16_t)*strip >= first) {
                return false;
            }
        }
    }
    return strip == end || (end - strip == 1 && *strip == 0);
}

static int classify_clear_target(const Sint32 *vertices, const Sint16 *list,
                                 const NJS_TEXMEMLIST *image,
                                 const NJS_TEXMEMLIST *tile, Sint16 *overlay)
{
    enum {
        IMAGE_MATERIAL = 0x2513,
        TILE_MATERIAL = 0x2511,
        CAPTURE_TEXTURE = 0x3408,
        BILINEAR = 0x4000,
        STRIP = ((STRIP_USE_ALPHA | STRIP_IGNORE_SPECULAR) << 8) | CNK_CS_UVN
    };
    if (_nj_control_3d_flag_ || _nj_screen_.w != 640.0F ||
        _nj_screen_.h != 480.0F) {
        return TARGET_PAINT_ALL;
    }
    if (!image || !tile) {
        return TARGET_PAINT_ALL;
    }
    uint32_t img_fmt = image->texparambuffer & PVR_TCW_FMT_MASK;
    uint32_t tile_fmt = tile->texparambuffer & PVR_TCW_FMT_MASK;
    if ((img_fmt != (2U << PVR_TCW_FMT_SHIFT) &&
         img_fmt != (0U << PVR_TCW_FMT_SHIFT)) ||
        tile_fmt != (2U << PVR_TCW_FMT_SHIFT)) {
        return TARGET_PAINT_ALL;
    }
    if (list[0] != IMAGE_MATERIAL || list[1] != 4 ||
        list[6] != CAPTURE_TEXTURE || (list[7] & ~1) != BILINEAR ||
        list[8] != STRIP || list[9] <= 0) {
        return TARGET_PAINT_ALL;
    }
    const Sint16 *second = list + 10 + list[9];
    if (second[0] != TILE_MATERIAL || second[1] != 2 ||
        second[4] != CAPTURE_TEXTURE || second[5] != (list[7] ^ 1) ||
        second[6] != STRIP || second[7] <= 0 ||
        second[8 + second[7]] != CNK_CE) {
        return TARGET_PAINT_ALL;
    }
    unsigned type = (Uint16)vertices[0];
    unsigned count = (Uint32)vertices[1] >> 16;
    unsigned stride = (type == CNK_CV_D8) ? 4U : 7U;
    if ((type != CNK_CV_D8 && type != CNK_CV_VN_D8) || !count ||
        (Uint16)vertices[1] != 0U ||
        ((Uint32)vertices[0] >> 16) != 1U + count * stride ||
        (Uint16)vertices[2U + count * stride] != CNK_CE) {
        return TARGET_PAINT_ALL;
    }
    for (unsigned i = 0; i < count; ++i) {
        vertices += stride;
        if ((Uint32)vertices[1] >> 24) {
            if (i + 4U < count || second[7] != 14 || second[8] != 1 ||
                second[9] != 4 || !clear_target_strips(list + 10, second, i)) {
                return TARGET_PAINT_ALL;
            }
            __builtin_memcpy(overlay, list, TARGET_IMAGE_WORDS * sizeof(*list));
            __builtin_memcpy(overlay + TARGET_IMAGE_WORDS, second,
                             TARGET_TILE_WORDS * sizeof(*list));
            return TARGET_PAINT_TILE;
        }
    }
    return TARGET_PAINT_EMPTY;
}

void graffiti_target_draw(struct Model *target)
{
    CnkObject *object = (CnkObject *)target;
    if (!object) {
        return;
    }
    CnkModel *mesh = object->model;
    if (object->child || object->sibling || !mesh ||
        (object->evalflags & NJD_EVAL_HIDE) || !mesh->vlist || !mesh->plist ||
        !_nj_current_texlist || _nj_current_texlist->nbTexture != 2 ||
        !_nj_current_texlist->textures) {
        njCnkSimpleDrawObject(object);
        return;
    }
    const NJS_TEXNAME *textures = _nj_current_texlist->textures;
    _Alignas(4) Sint16 overlay[TARGET_IMAGE_WORDS + TARGET_TILE_WORDS];
    switch (classify_clear_target(
        mesh->vlist, mesh->plist, ninja_texmem_from_handle(textures[0].texaddr),
        ninja_texmem_from_handle(textures[1].texaddr), overlay)) {
    case TARGET_PAINT_EMPTY: {
        /* copy_target_model moves the vertex list away from its program.
         * The classifier proved a diffuse/ambient image followed by a
         * diffuse tile. Simple ignores ambient, the tile replaces diffuse
         * and blend, and both texture selections remain observable. */
        const Sint16 *image = mesh->plist;
        Sint16 *tile = mesh->plist + 10 + image[9];
        ninja_ensure_ta_ready();
        s_simple.intensity_mode = 0;
        njSetkmCnkTextureNum((Uint16)image[6], (Uint16)image[7]);
        njCnkSetMaterial((Uint16)tile[0], (Uint32 *)(tile + 2),
                         (NJS_ARGB *)s_simple.diffuse, NULL, NULL);
        njSetkmCnkTextureNum((Uint16)tile[4], (Uint16)tile[5]);
        ninja_flush_stream();
        break;
    }
    case TARGET_PAINT_TILE: {
        CnkObject tile = *object;
        CnkModel decal = *mesh;
        decal.plist = overlay;
        tile.model = &decal;
        njCnkSimpleDrawObject(&tile);
        break;
    }
    default:
        njCnkSimpleDrawObject(object);
        break;
    }
}

/* Part 5: Full/Normal chunk renderer (njCnkDrawModel, njCnkDrawObject). */

static NJS_ARGB s_normal_diffuse = {1.0F, 1.0F, 1.0F, 1.0F};
static NJS_ARGB s_normal_ambient = {0.0F, 0.0F, 0.0F, 0.0F};
static NJS_ARGB s_normal_specular = {0.0F, 0.0F, 0.0F, 0.0F};
static Int s_normal_clip_count = 0;
static Int s_normal_last_vheader = CNK_CE;

static Int normal_transform_vlist(const Sint16 *list, NormalVertex *vertices,
                                  uint32_t cap)
{
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx;
    float cy = _nj_screen_.cy;
    Int last_header = CNK_CE;
    Int header;

    while ((header = *list++) != CNK_CE) {
        last_header = header;
        Int size = (Uint16)*list++;
        uint32_t offset = (Uint16)*list++;
        uint32_t count = (Uint16)*list++;
        uint32_t kind = (uint32_t)header & 0xffU;
        uint32_t stride = cnk_vkind_words(kind);
        if (!vertices || size < 1 || stride == 0U || offset > cap ||
            count > cap - offset || (uint32_t)(size - 1) < count * stride) {
            return CNK_CE;
        }
        if (!offset) {
            s_normal_clip_count = 0;
        }
        NormalVertex *dst = vertices + offset;
        const bool alloc_lines = cnk_p1_cache_aligned(dst);
        const uint32_t *src = (const uint32_t *)list;
        Int clipped = 0;
        _nj_calc_vertex_ += (Int)count;

        for (uint32_t i = 0U; i < count; ++i) {
            shz_vec3_t pos = shine_load3((const float *)src);
            shz_vec3_t v = shz_xmtrx_transform_point3(pos);
            float ooz = (v.z != 0.0F) ? (1.0F / v.z) : -1.0e6F;
            if (alloc_lines) {
                shz_dcache_alloc_line(&dst[i]);
                shz_dcache_alloc_line((char *)&dst[i] + 32);
            }
            dst[i].clip = (v.z <= 1.0F) ? 1 : 0;
            clipped += dst[i].clip;
            dst[i].dmy1 = 0U;
            dst[i].ninja_flag = 0;
            dst[i].user_flag = 0;
            dst[i].p.x = v.x;
            dst[i].p.y = v.y;
            dst[i].p.z = v.z;
            dst[i].vtype = 0;
            dst[i].v.x = 0.0F;
            dst[i].v.y = 0.0F;
            dst[i].v.z = -1.0F;
            dst[i].col.argb[0] = 0xffffffffU;
            dst[i].col.argb[1] = 0U;
            dst[i].sx = v.x * sx * ooz + cx;
            dst[i].sy = v.y * sy * ooz + cy;
            dst[i].ooz = ooz;

            switch (kind) {
            case CNK_CV:
                src += 3;
                break;
            case CNK_CV_D8:
                dst[i].vtype = 1;
                dst[i].col.argb[0] = src[3];
                src += 4;
                break;
            case CNK_CV_UF:
            case CNK_CV_NF:
            case CNK_CV_S5:
            case CNK_CV_S4:
            case CNK_CV_IN:
            case CNK_CV_SH:
                src += 4;
                break;
            case CNK_CV_VN: {
                shz_vec3_t nrm = shine_load3((const float *)(src + 3));
                shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                dst[i].v.x = nv.x;
                dst[i].v.y = nv.y;
                dst[i].v.z = nv.z;
                src += 6;
                break;
            }
            case CNK_CV_VN_D8: {
                shz_vec3_t nrm = shine_load3((const float *)(src + 3));
                shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                dst[i].vtype = 2;
                dst[i].v.x = nv.x;
                dst[i].v.y = nv.y;
                dst[i].v.z = nv.z;
                dst[i].col.argb[0] = src[6];
                src += 7;
                break;
            }
            case CNK_CV_VN_UF:
            case CNK_CV_VN_NF:
            case CNK_CV_VN_S5:
            case CNK_CV_VN_S4:
            case CNK_CV_VN_IN:
                src += 7;
                break;
            case CNK_CV_VN_SH:
                src += 8;
                break;
            case CNK_CV_VNX:
            case CNK_CV_VNX_D8:
            case CNK_CV_VNX_UF: {
                const Sint16 *sn = (const Sint16 *)(src + 3);
                shz_vec3_t nrm = shz_vec3_init((float)sn[0] * VNX_UNIT_SCALE,
                                               (float)sn[1] * VNX_UNIT_SCALE,
                                               (float)sn[2] * VNX_UNIT_SCALE);
                shz_vec3_t nv = shz_xmtrx_transform_vec3(nrm);
                dst[i].v.x = nv.x;
                dst[i].v.y = nv.y;
                dst[i].v.z = nv.z;
                if (kind == CNK_CV_VNX_D8) {
                    dst[i].vtype = 2;
                    dst[i].col.argb[0] = src[5];
                    src += 6;
                } else {
                    src += (kind == CNK_CV_VNX_UF) ? 6 : 5;
                }
                break;
            }
            default:
                return CNK_CE;
            }
        }
        s_normal_clip_count += clipped;
        list += size * 2 - 2;
    }
    return last_header;
}

static void normal_draw_plist(Sint16 *words, Int clipped,
                              const NormalVertex *vertices,
                              const ModelRun *program)
{
    static const MaterialTarget target = {&s_normal_diffuse, &s_normal_ambient,
                                          &s_normal_specular, false};
    ModelCursor cursor;
    start_model(&cursor, words, program);
    while (cursor.next) {
        const ModelRun *run = cursor.run;
        const ModelOp *op = model_op(run);
        Sint16 *strip = begin_run(&cursor, op, &target);
        if (!strip) {
            return;
        }
        Sint16 header = strip[0];
        Sint16 type = op ? CNK_CS + (op->mode & RUN_FORMAT) : header & 255;
        unsigned size = (Uint16)strip[1];
        unsigned count_word = (Uint16)strip[2];
        Sint16 *list = strip + 3;
        Uint32 h = (Uint16)header;
        if (_nj_control_3d_flag_ & CTRL3D_CNK_CONSTANT_ATTR) {
            h &= _nj_constant_attr_and_;
            h |= _nj_constant_attr_or_;
        }
        Int flags = (Int)((Sint16)h >> 8);
        bool trans = (flags & STRIP_USE_ALPHA) != 0;
        bool has_uv = (type == CNK_CS_UVN || type == CNK_CS_UVH ||
                       type == CNK_CS_UVN_VN || type == CNK_CS_UVH_VN ||
                       type == CNK_CS_UVN_D8 || type == CNK_CS_UVH_D8);
        bool has_vn = (type == CNK_CS_VN || type == CNK_CS_UVN_VN ||
                       type == CNK_CS_UVH_VN);
        bool has_sd8 = (type == CNK_CS_D8 || type == CNK_CS_UVN_D8 ||
                        type == CNK_CS_UVH_D8);
        bool env_map = (!has_uv && (flags & STRIP_ENV_MAP) != 0);
        bool textured = has_uv || env_map;
        bool double_sided = (flags & STRIP_DOUBLE_SIDED) != 0;
        float uv_scale = (type == CNK_CS_UVN || type == CNK_CS_UVN_VN ||
                          type == CNK_CS_UVN_D8)
                             ? (1.0F / 256.0F)
                             : (1.0F / 1024.0F);

        /* Unlit strips use diffuse; lit strips start from ambient or vertex D8.
         */
        NJS_ARGB base_mat =
            (flags & STRIP_IGNORE_LIGHT)
                ? s_normal_diffuse
                : ((flags & STRIP_IGNORE_AMBIENT)
                       ? (NJS_ARGB){s_normal_diffuse.a, 0.0F, 0.0F, 0.0F}
                       : (NJS_ARGB){s_normal_diffuse.a, s_normal_ambient.r,
                                    s_normal_ambient.g, s_normal_ambient.b});
        uint32_t const_argb = njRgbPack(&base_mat);

        uint32_t stride =
            1U + (has_uv ? 2U : 0U) + (has_vn ? 3U : 0U) + (has_sd8 ? 2U : 0U);
        uint32_t strips = (uint32_t)count_word & 0x3fffU;
        uint32_t user_skip = ((uint32_t)count_word >> 14) & 3U;

        ShineHwList req =
            trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
        uint32_t est = run_bound(run, op, size, count_word, stride, 0U, 1U, 1U);
        ShineSqStream *stream;
        ShineHwList actual;
        stream = ninja_model_stream(req, est, &actual);
        if (stream) {
            CnkPolyHeaderCfg cfg = {
                .trans = (actual != SHINE_HW_LIST_OPAQUE_POLY),
                .textured = textured,
                .gouraud = !(flags & STRIP_FLAT_SHADE),
                .offset = false,
                .color_fmt = CNK_COLOR_PACKED,
                .face_color = NULL,
                .offset_color = NULL,
            };
            uint32_t words[4];
            build_cnk_poly_words(&cfg, actual, words);
            if (double_sided) {
                words[1] = (words[1] & ~PVR_ISP_CULL_MASK) |
                           (1U << PVR_ISP_CULL_SHIFT);
            }
            if (actual == SHINE_HW_LIST_TRANS_POLY &&
                (words[0] & PVR_PCW_SHADOW) != 0U && !s_receiver.active) {
                cover_cnk_tm_run(op);
            }
            uint32_t *sq = shine_sq_prepare(stream);
            sq = emit_cnk_header_words(sq, words, &cfg);

            typedef struct {
                const NormalVertex *v;
                float u, vtex;
                uint32_t col;
            } NormalCorner;

            const Sint16 *p = list;
            for (uint32_t s = 0U; s < strips; ++s) {
                int raw = *p++;
                int len = (raw < 0) ? -raw : raw;
                if (len < 3) {
                    break;
                }
                sq = cnk_sq_reserve(stream, sq, 4);

                if (!clipped) {
                    for (int k = 0; k < len; ++k) {
                        const NormalVertex *v = &vertices[(uint16_t)p[0]];
                        const Sint16 *attr = p + 1;
                        float tu = env_map ? (v->v.x * 0.5F + 0.5F) : 0.0F;
                        float tv = env_map ? (v->v.y * 0.5F + 0.5F) : 0.0F;
                        if (has_uv) {
                            tu = (float)attr[0] * uv_scale;
                            tv = (float)attr[1] * uv_scale;
                            attr += 2;
                        }
                        uint32_t col = const_argb;
                        if (has_sd8) {
                            col = ((uint32_t)(uint16_t)attr[0]) |
                                  ((uint32_t)(uint16_t)attr[1] << 16);
                        } else if (v->vtype == 1 || v->vtype == 2) {
                            col = v->col.argb[0];
                        }
                        p += stride;
                        if (k >= 2) {
                            p += user_skip;
                        }
                        uint32_t cmd =
                            (k == len - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
                        sq = emit_pvr_vtx_packed(sq, cmd, v->sx, v->sy, v->ooz,
                                                 tu, tv, col, 0U);
                    }
                    continue;
                }

                NormalCorner hold[2];
                int held = 0;
                bool in_run = false;

                for (int k = 0; k < len; ++k) {
                    const NormalVertex *v = &vertices[(uint16_t)p[0]];
                    const Sint16 *attr = p + 1;
                    float tu = env_map ? (v->v.x * 0.5F + 0.5F) : 0.0F;
                    float tv = env_map ? (v->v.y * 0.5F + 0.5F) : 0.0F;
                    if (has_uv) {
                        tu = (float)attr[0] * uv_scale;
                        tv = (float)attr[1] * uv_scale;
                        attr += 2;
                    }
                    uint32_t col = const_argb;
                    if (has_sd8) {
                        uint32_t raw_d8 = ((uint32_t)(uint16_t)attr[0]) |
                                          ((uint32_t)(uint16_t)attr[1] << 16);
                        col = raw_d8;
                    } else if (v->vtype == 1 || v->vtype == 2) {
                        col = v->col.argb[0];
                    }
                    p += stride;
                    if (k >= 2) {
                        p += user_skip;
                    }

                    if (v->clip) {
                        if (in_run) {
                            sq = emit_pvr_vtx_packed(
                                sq, SHINE_PVR_EOL, hold[0].v->sx, hold[0].v->sy,
                                hold[0].v->ooz, hold[0].u, hold[0].vtex,
                                hold[0].col, 0U);
                            in_run = false;
                        }
                        held = 0;
                        continue;
                    }

                    NormalCorner cur = {v, tu, tv, col};
                    if (!in_run) {
                        if (held < 2) {
                            hold[held++] = cur;
                        } else {
                            sq = emit_pvr_vtx_packed(
                                sq, SHINE_PVR_VERTEX, hold[0].v->sx,
                                hold[0].v->sy, hold[0].v->ooz, hold[0].u,
                                hold[0].vtex, hold[0].col, 0U);
                            sq = emit_pvr_vtx_packed(
                                sq, SHINE_PVR_VERTEX, hold[1].v->sx,
                                hold[1].v->sy, hold[1].v->ooz, hold[1].u,
                                hold[1].vtex, hold[1].col, 0U);
                            hold[0] = cur;
                            held = 1;
                            in_run = true;
                        }
                    } else {
                        sq = emit_pvr_vtx_packed(sq, SHINE_PVR_VERTEX,
                                                 hold[0].v->sx, hold[0].v->sy,
                                                 hold[0].v->ooz, hold[0].u,
                                                 hold[0].vtex, hold[0].col, 0U);
                        hold[0] = cur;
                    }
                }
                if (in_run) {
                    sq = emit_pvr_vtx_packed(sq, SHINE_PVR_EOL, hold[0].v->sx,
                                             hold[0].v->sy, hold[0].v->ooz,
                                             hold[0].u, hold[0].vtex,
                                             hold[0].col, 0U);
                }
            }
            cnk_sq_finish(stream, sq);
        }
    }
}

static Int normal_draw_model(CnkModel *model)
{
    if (!model) {
        return 0;
    }
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F) {
        if (njCnkModelClip(model) ||
            scene_wall_hides_sphere(model->center.x, model->center.y,
                                    model->center.z, model->r)) {
            return -1;
        }
    }

    uint32_t single_cnt = cnk_single_vlist_count(model);
    NormalVertex *vertices = (NormalVertex *)(void *)_nj_vertex_buf_;
    uint32_t vcap = cnk_vbuf_capacity(sizeof(NormalVertex));

    if (model->vlist) {
        s_normal_last_vheader = normal_transform_vlist(
            (const Sint16 *)model->vlist, vertices, vcap);
        if (s_normal_last_vheader == CNK_CE) {
            return 0;
        }
    }
    if (model->plist) {
        prepare_cnk_tm_model(&vertices[0].sx, single_cnt,
                             (uint32_t)sizeof(NormalVertex),
                             single_cnt > 0U && s_normal_clip_count == 0);
        normal_draw_plist(model->plist, s_normal_clip_count, vertices,
                          model_program(model));
    }
    return 0;
}

static void normal_draw_object_tree(CnkObject *object)
{
    while (object) {
        Uint32 flags = object->evalflags;
        if ((flags & EVAL_UNIT_TRANSFORM) == EVAL_UNIT_TRANSFORM) {
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = normal_draw_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    normal_draw_object_tree(object->child);
                }
            }
        } else {
            njPushMatrixEx();
            if (!(flags & NJD_EVAL_UNIT_POS)) {
                njTranslateEx((NJS_VECTOR *)object->pos);
            }
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                njRotateEx(object->ang, (Sint32)(flags & NJD_EVAL_ZXY_ANG));
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) {
                njScaleEx((NJS_VECTOR *)object->scl);
            }
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = normal_draw_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    normal_draw_object_tree(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void njCnkDrawModel(void *model)
{
    ninja_ensure_ta_ready();
    normal_draw_model((CnkModel *)model);
    ninja_flush_stream();
}

void njCnkDrawObject(void *object)
{
    ninja_ensure_ta_ready();
    SHZ_PREFETCH(object);
    normal_draw_object_tree((CnkObject *)object);
    ninja_flush_stream();
}

/* =========================================================================
 * PART 6: CHUNK MOTION INTERPOLATORS & TREE EVALUATORS
 * ========================================================================= */

typedef struct {
    Uint32 keyframe;
    Float key[4];
} CnkQuatKey;

static struct {
    void *mdata;
    Float frame;
    Uint32 nb_frames;
    Uint32 data_cnt;
    Uint32 spline;
    Uint32 data_type;
    void **keys_p;
    Uint32 *keys_nb;
} s_mot;

static void mot_load_record(void)
{
    switch (s_mot.data_cnt) {
    case 1: {
        NJS_MDATA1 *e = (NJS_MDATA1 *)s_mot.mdata;
        s_mot.keys_p = e->p;
        s_mot.keys_nb = e->nb;
        break;
    }
    case 2: {
        NJS_MDATA2 *e = (NJS_MDATA2 *)s_mot.mdata;
        s_mot.keys_p = e->p;
        s_mot.keys_nb = e->nb;
        break;
    }
    case 3: {
        NJS_MDATA3 *e = (NJS_MDATA3 *)s_mot.mdata;
        s_mot.keys_p = e->p;
        s_mot.keys_nb = e->nb;
        break;
    }
    case 4: {
        NJS_MDATA4 *e = (NJS_MDATA4 *)s_mot.mdata;
        s_mot.keys_p = e->p;
        s_mot.keys_nb = e->nb;
        break;
    }
    default:
        s_mot.keys_p = NULL;
        s_mot.keys_nb = NULL;
        break;
    }
}

static void mot_advance_record(void)
{
    switch (s_mot.data_cnt) {
    case 1:
        s_mot.mdata = (NJS_MDATA1 *)s_mot.mdata + 1;
        break;
    case 2:
        s_mot.mdata = (NJS_MDATA2 *)s_mot.mdata + 1;
        break;
    case 3:
        s_mot.mdata = (NJS_MDATA3 *)s_mot.mdata + 1;
        break;
    case 4:
        s_mot.mdata = (NJS_MDATA4 *)s_mot.mdata + 1;
        break;
    default:
        break;
    }
}

static Uint32 mot_find_key_f(const NJS_MKEY_F *keys, Uint32 nb, Float frame)
{
    Uint32 lower = 0U, upper = nb, f = (Uint32)frame;
    while (upper - lower > 1U) {
        Uint32 mid = (lower + upper) >> 1;
        if (f >= keys[mid].keyframe) {
            lower = mid;
        } else {
            upper = mid;
        }
    }
    return lower;
}

static Uint32 mot_find_key_a(const NJS_MKEY_A *keys, Uint32 nb, Float frame)
{
    Uint32 lower = 0U, upper = nb, f = (Uint32)frame;
    while (upper - lower > 1U) {
        Uint32 mid = (lower + upper) >> 1;
        if (f >= keys[mid].keyframe) {
            lower = mid;
        } else {
            upper = mid;
        }
    }
    return lower;
}

static Uint32 mot_find_key_q(const CnkQuatKey *keys, Uint32 nb, Float frame)
{
    Uint32 lower = 0U, upper = nb, f = (Uint32)frame;
    while (upper - lower > 1U) {
        Uint32 mid = (lower + upper) >> 1;
        if (f >= keys[mid].keyframe) {
            lower = mid;
        } else {
            upper = mid;
        }
    }
    return lower;
}

static void mot_interp_f(const NJS_MKEY_F *keys, Uint32 idx, Uint32 nb,
                         Float frame, bool spline, Float out[3])
{
    Uint32 next = (idx + 1U == nb) ? 0U : (idx + 1U);
    const NJS_MKEY_F *k0 = &keys[idx];
    const NJS_MKEY_F *k1 = &keys[next];
    Sint32 diff = (Sint32)(k1->keyframe - k0->keyframe);
    float span = (diff > 0) ? (float)diff : 1.0F;
    float t = (frame - (float)k0->keyframe) / span;

    if (!spline) {
        float s = 1.0F - t;
        out[0] = k0->key[0] * s + k1->key[0] * t;
        out[1] = k0->key[1] * s + k1->key[1] * t;
        out[2] = k0->key[2] * s + k1->key[2] * t;
        return;
    }

    Uint32 prev = (idx == 0U) ? (nb - 1U) : (idx - 1U);
    Uint32 after = (next + 1U == nb) ? 0U : (next + 1U);
    const NJS_MKEY_F *kb = &keys[prev];
    const NJS_MKEY_F *ka = &keys[after];
    float t2 = t * t, t3 = t * t2;
    float w0 = (2.0F * t2 - t - t3) * 0.5F;
    float w1 = 1.5F * t3 - 2.5F * t2 + 1.0F;
    float w2 = 0.5F * t - 1.5F * t3 + 2.0F * t2;
    float w3 = (t3 - t2) * 0.5F;
    out[0] =
        w0 * kb->key[0] + w1 * k0->key[0] + w2 * k1->key[0] + w3 * ka->key[0];
    out[1] =
        w0 * kb->key[1] + w1 * k0->key[1] + w2 * k1->key[1] + w3 * ka->key[1];
    out[2] =
        w0 * kb->key[2] + w1 * k0->key[2] + w2 * k1->key[2] + w3 * ka->key[2];
}

static void mot_interp_a(const NJS_MKEY_A *keys, Uint32 idx, Uint32 nb,
                         Float frame, Angle out[3])
{
    Uint32 next = (idx + 1U == nb) ? 0U : (idx + 1U);
    const NJS_MKEY_A *k0 = &keys[idx];
    const NJS_MKEY_A *k1 = &keys[next];
    Sint32 diff = (Sint32)(k1->keyframe - k0->keyframe);
    float span = (diff > 0) ? (float)diff : 1.0F;
    float t = (frame - (float)k0->keyframe) / span;
    float s = 1.0F - t;
    out[0] = (Angle)((float)k0->key[0] * s + (float)k1->key[0] * t);
    out[1] = (Angle)((float)k0->key[1] * s + (float)k1->key[1] * t);
    out[2] = (Angle)((float)k0->key[2] * s + (float)k1->key[2] * t);
}

static void mot_interp_q(const CnkQuatKey *keys, Uint32 idx, Uint32 nb,
                         Float frame, Float q[4])
{
    Uint32 next = (idx + 1U == nb) ? 0U : (idx + 1U);
    const CnkQuatKey *k0 = &keys[idx];
    const CnkQuatKey *k1 = &keys[next];
    Sint32 diff = (Sint32)(k1->keyframe - k0->keyframe);
    float span = (diff > 0) ? (float)diff : 1.0F;
    float t = (frame - (float)k0->keyframe) / span;
    float s = 1.0F - t;
    float dot = shz_fipr(k0->key[0], k0->key[1], k0->key[2], k0->key[3],
                         k1->key[0], k1->key[1], k1->key[2], k1->key[3]);
    if (dot < 0.0F) {
        t = -t;
    }
    float q0 = k0->key[0] * s + k1->key[0] * t;
    float q1 = k0->key[1] * s + k1->key[1] * t;
    float q2 = k0->key[2] * s + k1->key[2] * t;
    float q3 = k0->key[3] * s + k1->key[3] * t;
    float len2 = shz_fipr(q0, q1, q2, q3, q0, q1, q2, q3);
    float inv = (len2 > 1.0e-12F) ? shz_inv_sqrtf_fsrra(len2) : 1.0F;
    q[0] = q0 * inv;
    q[1] = q1 * inv;
    q[2] = q2 * inv;
    q[3] = q3 * inv;
}

static bool start_cnk_motion(NJS_MOTION *motion, Float frame)
{
    if (motion) {
        if (frame >= (Float)motion->nbFrame) {
            return false;
        }
        s_mot.data_cnt = motion->inp_fn & ~NJD_MTYPE_MASK;
        s_mot.spline = ((motion->inp_fn & NJD_MTYPE_MASK) != 0) ? 1U : 0U;
        s_mot.data_type = motion->type;
        s_mot.mdata = motion->mdata;
        s_mot.nb_frames = motion->nbFrame;
    } else {
        s_mot.data_cnt = 0U;
        s_mot.spline = 0U;
        s_mot.data_type = 0U;
        s_mot.mdata = NULL;
        s_mot.nb_frames = 0U;
    }
    s_mot.frame = frame;
    return true;
}

void njSetCnkCurrentMotion(NJS_MOTION *motion, Float frame)
{
    start_cnk_motion(motion, frame);
}

void njGetCnkMotionTranslate(Float *pos, Int spline_flag)
{
    mot_load_record();
    const NJS_MKEY_F *keys = (const NJS_MKEY_F *)s_mot.keys_p[0];
    Uint32 nb = s_mot.keys_nb[0];
    Uint32 idx = mot_find_key_f(keys, nb, s_mot.frame);
    mot_interp_f(keys, idx, nb, s_mot.frame, spline_flag != 0, pos);
}

void njGetCnkMotionRotate(Angle *ang, Int spline_flag)
{
    (void)spline_flag; /* Ninja angle tables use linear interpolation in both
                          slots */
    mot_load_record();
    Uint32 factor = (s_mot.data_type & NJD_MTYPE_POS_0) ? 1U : 0U;
    const NJS_MKEY_A *keys = (const NJS_MKEY_A *)s_mot.keys_p[factor];
    Uint32 nb = s_mot.keys_nb[factor];
    Uint32 idx = mot_find_key_a(keys, nb, s_mot.frame);
    mot_interp_a(keys, idx, nb, s_mot.frame, ang);
}

typedef Int (*CnkDrawModelFn)(void *model);

static void eval_motion_node(CnkObject *node, bool root_zxy, bool use_spline)
{
    mot_load_record();
    Uint32 factor = 0U;

    /* Position */
    if ((s_mot.data_type & NJD_MTYPE_POS_0) && s_mot.keys_p &&
        s_mot.keys_p[factor]) {
        const NJS_MKEY_F *keys = (const NJS_MKEY_F *)s_mot.keys_p[factor];
        Uint32 nb = s_mot.keys_nb[factor];
        Float pos[3];
        mot_interp_f(keys, mot_find_key_f(keys, nb, s_mot.frame), nb,
                     s_mot.frame, use_spline, pos);
        njTranslateEx((NJS_VECTOR *)pos);
    } else {
        njTranslateEx((NJS_VECTOR *)node->pos);
    }
    if (s_mot.data_type & NJD_MTYPE_POS_0) {
        ++factor;
    }

    /* Rotation (Euler wins over Quaternion if both bits set) */
    if (s_mot.data_type & NJD_MTYPE_ANG_1) {
        if (s_mot.keys_p && s_mot.keys_p[factor]) {
            const NJS_MKEY_A *keys = (const NJS_MKEY_A *)s_mot.keys_p[factor];
            Uint32 nb = s_mot.keys_nb[factor];
            Angle ang[3];
            mot_interp_a(keys, mot_find_key_a(keys, nb, s_mot.frame), nb,
                         s_mot.frame, ang);
            njRotateEx(ang, root_zxy ? 1 : 0);
        } else {
            njRotateEx(node->ang, root_zxy ? 1 : 0);
        }
        ++factor;
    } else if (s_mot.data_type & 0x2000U) { /* NJD_MTYPE_QUAT_1 */
        if (s_mot.keys_p && s_mot.keys_p[factor]) {
            const CnkQuatKey *keys = (const CnkQuatKey *)s_mot.keys_p[factor];
            Uint32 nb = s_mot.keys_nb[factor];
            Float q[4];
            mot_interp_q(keys, mot_find_key_q(keys, nb, s_mot.frame), nb,
                         s_mot.frame, q);
            shz_xmtrx_rotate_quat(shz_quat_init(q[0], q[1], q[2], q[3]));
        } else {
            njRotateEx(node->ang, (Sint32)(node->evalflags & NJD_EVAL_ZXY_ANG));
        }
        ++factor;
    } else {
        njRotateEx(node->ang, root_zxy ? 1 : 0);
    }

    /* Scale */
    if ((s_mot.data_type & NJD_MTYPE_SCL_2) && s_mot.keys_p &&
        s_mot.keys_p[factor]) {
        const NJS_MKEY_F *keys = (const NJS_MKEY_F *)s_mot.keys_p[factor];
        Uint32 nb = s_mot.keys_nb[factor];
        Float scl[3];
        mot_interp_f(keys, mot_find_key_f(keys, nb, s_mot.frame), nb,
                     s_mot.frame, use_spline, scl);
        njScaleEx((NJS_VECTOR *)scl);
    } else {
        njScaleEx((NJS_VECTOR *)node->scl);
    }

    mot_advance_record();
}

static void draw_cnk_motion_tree(CnkObject *object, bool root_zxy,
                                 bool use_spline, CnkDrawModelFn draw_fn)
{
    while (object) {
        bool pushed = true;
        if (!(object->evalflags & NJD_EVAL_SKIP)) {
            njPushMatrixEx();
            eval_motion_node(object, root_zxy, use_spline);
        } else {
            bool has_pos = object->pos[0] != 0.0F || object->pos[1] != 0.0F ||
                           object->pos[2] != 0.0F;
            bool has_ang =
                (object->ang[0] | object->ang[1] | object->ang[2]) != 0;
            bool has_scl = object->scl[0] != 1.0F || object->scl[1] != 1.0F ||
                           object->scl[2] != 1.0F;
            if (!has_pos && !has_ang && !has_scl) {
                pushed = false;
            } else {
                njPushMatrixEx();
                if (has_pos) {
                    njTranslateEx((NJS_VECTOR *)object->pos);
                }
                if (has_ang) {
                    njRotateEx(object->ang,
                               (Sint32)(object->evalflags & NJD_EVAL_ZXY_ANG));
                }
                if (has_scl) {
                    njScaleEx((NJS_VECTOR *)object->scl);
                }
            }
        }

        if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
            draw_fn(object->model);
        }
        if (object->child) {
            draw_cnk_motion_tree(object->child, root_zxy, use_spline, draw_fn);
        }
        if (pushed) {
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void njCnkEasyDrawMotion(void *object, NJS_MOTION *motion, Float frame)
{
    CnkObject *root = (CnkObject *)object;
    if (!root || !start_cnk_motion(motion, frame)) {
        return;
    }
    bool root_zxy = (root->evalflags & NJD_EVAL_ZXY_ANG) != 0;
    ninja_ensure_ta_ready();
    draw_cnk_motion_tree(root, root_zxy, false, _njCnkEasyDrawModel);
    ninja_flush_stream();
}

void njCnkSimpleDrawMotion(void *object, NJS_MOTION *motion, Float frame)
{
    CnkObject *root = (CnkObject *)object;
    if (!root || !start_cnk_motion(motion, frame)) {
        return;
    }
    bool root_zxy = (root->evalflags & NJD_EVAL_ZXY_ANG) != 0;
    ninja_ensure_ta_ready();
    draw_cnk_motion_tree(root, root_zxy, s_mot.spline != 0U,
                         _njCnkSimpleDrawModel);
    ninja_flush_stream();
}

typedef struct {
    Uint32 control_3d;
    Uint32 attr_and;
    Uint32 attr_or;
    NJS_ARGB material;
    Uint32 blend_mode;
    NJS_TEXLIST *texlist;
    Uint32 tex_id;
    Uint32 tex_bank;
    Uint32 tex_color;
    Uint32 ctx_global;
    Uint32 ctx_isp;
    Uint32 ctx_tsp;
    Uint32 ctx_tcw;
    __typeof__(s_easy) easy;
    __typeof__(s_simple) simple;
} PredrawState;

static PredrawState s_predraw_before, s_predraw_after;

static void capture_predraw_state(PredrawState *out)
{
    out->control_3d = _nj_control_3d_flag_;
    out->attr_and = _nj_constant_attr_and_;
    out->attr_or = _nj_constant_attr_or_;
    out->material = _nj_constant_material_;
    out->blend_mode = _nj_cnk_blend_mode_;
    out->texlist = _nj_current_texlist;
    out->tex_id = _nj_current_texture;
    out->tex_bank = _nj_current_texture_bank;
    out->tex_color = _nj_texglobal_color_;
    out->ctx_global = _nj_current_ctx_->GLOBALPARAMBUFFER;
    out->ctx_isp = _nj_current_ctx_->ISPPARAMBUFFER;
    out->ctx_tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    out->ctx_tcw = _nj_current_ctx_->TexturePARAMBUFFER;
    out->easy = s_easy;
    out->simple = s_simple;
}

static void apply_predraw_state(const PredrawState *in)
{
    _nj_control_3d_flag_ = in->control_3d;
    _nj_constant_attr_and_ = in->attr_and;
    _nj_constant_attr_or_ = in->attr_or;
    _nj_constant_material_ = in->material;
    _nj_cnk_blend_mode_ = in->blend_mode;
    _nj_current_texlist = in->texlist;
    _nj_current_texture = in->tex_id;
    _nj_current_texture_bank = in->tex_bank;
    _nj_texglobal_color_ = in->tex_color;
    _nj_current_ctx_->GLOBALPARAMBUFFER = in->ctx_global;
    _nj_current_ctx_->ISPPARAMBUFFER = in->ctx_isp;
    _nj_current_ctx_->TSPPARAMBUFFER = in->ctx_tsp;
    _nj_current_ctx_->TexturePARAMBUFFER = in->ctx_tcw;
    s_easy = in->easy;
    s_simple = in->simple;
}

void stage_predraw_save(void)
{
    capture_predraw_state(&s_predraw_before);
    shadow_ground_precollect();
}

void stage_predraw_restore(void)
{
    shadow_ground_finish_precollect();
    capture_predraw_state(&s_predraw_after);
    apply_predraw_state(&s_predraw_before);
}

void stage_predraw_apply(void)
{
    apply_predraw_state(&s_predraw_after);
}
#else
typedef int ninja_cnk_host_unused;
#endif
