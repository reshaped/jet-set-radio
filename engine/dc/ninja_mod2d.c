/* Shadow modifier volumes, 2D polygons, HW sprite batcher, and debug font. */
#if defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST)
#include "ninja_pvr.h"
#include "system/vertex_buffer.h"

#include <dc/render.h>
#ifdef DREAMCAST
#include <dc/timing.h>
#endif
#include <ninja_zam.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_scalar.h>
#include <shine/geometry.h>
#include <shine/project.h>
#include <shine/pvr/contour.h>
#include <shine/pvr/extrusion.h>
#include <shine/pvr/occluder.h>
#include <shine/pvr/packet.h>
#include <shine/transfer.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifdef DREAMCAST
#include <runtime/print.h>
#endif

#include "readout.h"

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

Int njCnkModelClip(CnkModel *model);
Uint32 njRgbPack(NJS_ARGB *color);
Sint32 njSetTextureNumG(Uint32 globalIndex);

#define CNK_MATOFF 16
#define CNK_VOLOFF 56
#define CNK_CV 34
#define CNK_CO_P3 56
#define CNK_CO_ST 58
#define CNK_CE 255
#define CTRL3D_TRANS_MODIFIER 0x2000U
#define EVAL_UNIT_TRANSFORM                                                    \
    (NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL)

typedef float Mod2dSqFloat __attribute__((__may_alias__));

static inline uint32_t f2u(float f)
{
    union {
        float f;
        uint32_t u;
    } u = {f};
    return u.u;
}

static inline uint32_t pack_uv16(float u, float v)
{
    return (f2u(u) & 0xffff0000U) | (f2u(v) >> 16);
}

static inline uint32_t *mod2d_sq_reserve(ShineSqStream *stream, uint32_t *sq)
{
#ifdef __sh__
    if (stream->direct_ta) {
        sq = (uint32_t *)(SHINE_SQ_APERTURE | ((uintptr_t)sq & 0x0000ffe0U));
    }
#else
    (void)stream;
#endif
    return (uint32_t *)__builtin_assume_aligned(sq, 32);
}

/* =========================================================================
 * PART 1: SHADOW GROUND OCCLUDERS, CONTOURS, EXTRUSIONS & MODIFIER VOLUMES
 * ========================================================================= */

typedef struct {
    Float x, y, ooz, z;
} ModVertex;

enum {
    MOD_MAX_POINTS = 256,
    MOD_MAX_FACES = 512,
    MOD_ALL_EDGES = 255,
    MOD_KEEP_TOPOLOGY = 256,
    MOD_ALL_OUTSIDE = 512,
    MAX_GROUND_SURFACES = 4,
    GROUND_EXIT_Y = 488,
    CAP_POINTS = 32
};

_Static_assert(4U * SHINE_CONTOUR_POINTS <= 3U * CAP_POINTS,
               "trisect extrusion rings must fit in ProjectedShadow.rings");

typedef struct {
    NJS_SCREEN screen;
    Float aspect_x, aspect_y;
    Uint32 control, pcw;
} ShadowViewState;

static struct {
    ShadowViewState player, previous;
    ShineOccluder surfaces[MAX_GROUND_SURFACES];
    unsigned count, joint_ordinal;
    uint32_t view_epoch;
    bool spans; /* some surface crosses the whole exit line */
    enum {
        GROUND_IDLE,
        GROUND_PRECOLLECT,
        GROUND_READY,
        GROUND_COLLECT,
        GROUND_DRAW
    } phase;
} s_ground;

static inline bool is_main_screen(void)
{
    return _nj_screen_.w == 640.0F && _nj_screen_.h == 480.0F &&
           _nj_screen_.cx == 320.0F && _nj_screen_.cy == 240.0F;
}

static ShadowViewState capture_shadow_view(void)
{
    return (ShadowViewState){_nj_screen_, _nj_scr_aspect_x_, _nj_scr_aspect_y_,
                             _nj_control_3d_flag_,
                             _nj_current_ctx_->GLOBALPARAMBUFFER};
}

static void restore_shadow_view(const ShadowViewState *v)
{
    _nj_screen_ = v->screen;
    _nj_scr_aspect_x_ = v->aspect_x;
    _nj_scr_aspect_y_ = v->aspect_y;
    _nj_control_3d_flag_ = v->control;
    _nj_current_ctx_->GLOBALPARAMBUFFER = v->pcw;
}

void shadow_ground_precollect(void)
{
    if (s_ground.phase != GROUND_IDLE || !is_main_screen() ||
        ninja_unit_depth != 0 ||
        (_nj_current_ctx_->GLOBALPARAMBUFFER & PVR_PCW_CLIP_MASK)) {
        return;
    }
    s_ground.phase = GROUND_PRECOLLECT;
    s_ground.count = 0;
    s_ground.view_epoch = ninja_view_epoch;
}

void shadow_ground_finish_precollect(void)
{
    if (s_ground.phase == GROUND_PRECOLLECT) {
        s_ground.phase = GROUND_READY;
    }
}

void shadow_ground_discard_precollect(void)
{
    if (s_ground.phase == GROUND_PRECOLLECT || s_ground.phase == GROUND_READY) {
        s_ground.phase = GROUND_IDLE;
        s_ground.count = 0;
    }
}

/* A depth write can expose a volume behind an earlier surface. Discard those
 * surfaces but keep collecting new ones. */
void shadow_ground_invalidate_depth(void)
{
    s_ground.count = 0;
}

int shadow_ground_begin(void)
{
    if (s_ground.phase == GROUND_PRECOLLECT) {
        shadow_ground_discard_precollect();
    }
    if ((s_ground.phase != GROUND_IDLE && s_ground.phase != GROUND_READY) ||
        !is_main_screen() || _nj_control_3d_flag_ ||
        (_nj_current_ctx_->GLOBALPARAMBUFFER & PVR_PCW_CLIP_MASK)) {
        return 0;
    }
    if (s_ground.phase != GROUND_READY || ninja_unit_depth != 0 ||
        s_ground.view_epoch != ninja_view_epoch) {
        s_ground.count = 0;
    }
    s_ground.joint_ordinal = 0;
    s_ground.player = capture_shadow_view();
    s_ground.phase = GROUND_COLLECT;
    return 1;
}

int shadow_ground_target(ShineOccluder **surfaces, unsigned **count,
                         unsigned *capacity, float *exit_y)
{
    if ((s_ground.phase != GROUND_COLLECT &&
         s_ground.phase != GROUND_PRECOLLECT) ||
        s_ground.count >= MAX_GROUND_SURFACES) {
        return 0;
    }
    *surfaces = s_ground.surfaces;
    *count = &s_ground.count;
    *capacity = MAX_GROUND_SURFACES;
    *exit_y = (float)GROUND_EXIT_Y;
    return 1;
}

static bool occluder_spans_view(const ShineOccluder *s)
{
    return s->left <= 0.0F && s->right >= 640.0F;
}

static void order_ground_surfaces(void)
{
    ShineOccluder *first = s_ground.surfaces;
    s_ground.spans = s_ground.count && occluder_spans_view(first);
    for (unsigned i = 1; i < s_ground.count; ++i) {
        ShineOccluder *p = &s_ground.surfaces[i];
        if (!occluder_spans_view(p)) {
            continue;
        }
        s_ground.spans = true;
        shz_vec3_t d =
            shz_vec3_sub(p->plane[p->edges], first->plane[first->edges]);
        float edge = (d.x < 0.0F) ? first->right : first->left;
        if (d.x * edge + d.y * (float)GROUND_EXIT_Y + d.z > 0.0F) {
            first = p;
        }
    }
    if (first != s_ground.surfaces) {
        ShineOccluder old = s_ground.surfaces[0];
        s_ground.surfaces[0] = *first;
        *first = old;
    }
}

void shadow_ground_use(void)
{
    if (s_ground.phase != GROUND_COLLECT) {
        return;
    }
    order_ground_surfaces();
    s_ground.previous = capture_shadow_view();
    restore_shadow_view(&s_ground.player);
    /* Synchronize once for the whole skater. A legacy joint that needs
     * clipping synchronizes its own cursors before it takes over. */
    njGetkmPointer();
    s_ground.phase = GROUND_DRAW;
}

void shadow_ground_end(void)
{
    if (s_ground.phase == GROUND_DRAW) {
        njSetkmPointer();
        restore_shadow_view(&s_ground.previous);
    }
    s_ground.phase = GROUND_IDLE;
}

/* Modifier packet emission helpers (32B headers, 64B triangles). */
static inline uint32_t modifier_pcw(ShineHwList list, bool is_last)
{
    uint32_t clip = _nj_current_ctx_->GLOBALPARAMBUFFER & PVR_PCW_CLIP_MASK;
    return PVR_PCW_MODIFIER_POLY | PVR_PCW_GROUP_EN |
           ((uint32_t)list << PVR_PCW_LIST_SHIFT) | clip |
           (is_last ? PVR_PCW_VOLUMES : 0U);
}

static inline uint32_t *emit_mod_header(uint32_t *sq, ShineHwList list,
                                        bool is_last)
{
    uint32_t *out = (uint32_t *)__builtin_assume_aligned(sq, 32);
    uint32_t pcw = modifier_pcw(list, is_last);
    uint32_t isp =
        is_last ? (1U << 29) : 0U; /* KM_MODIFIER_INCLUDE_LAST_POLY */
#ifdef __sh__
    __asm__ volatile("mov.l  %[pcw], @(0, %[d])\n\t"
                     "mov.l  %[isp], @(4, %[d])\n\t"
                     "pref   @%[d]"
                     : "=m"(*(uint32_t (*)[8])out)
                     : [d] "r"(out), [pcw] "r"(pcw), [isp] "r"(isp));
    return out + 8;
#else
    out[0] = pcw;
    out[1] = isp;
    out[2] = 0U;
    out[3] = 0U;
    out[4] = 0U;
    out[5] = 0U;
    out[6] = 0U;
    out[7] = 0U;
    shine_pvr_commit(out);
    return out + 8;
#endif
}

static bool emit_modifier_list_volume(ShineHwList list, const Sint16 *indices,
                                      const ModVertex *points, uint32_t faces,
                                      uint32_t stride, void **out_start,
                                      uint32_t *out_bytes)
{
    if (!faces) {
        return false;
    }
    uint32_t need_packets = 2U * faces + (faces > 1U ? 2U : 1U);
    ShineSqStream stream;
    ShineHwList actual;
    if (!ninja_open_stream(list, need_packets, &stream, &actual)) {
        return false;
    }
    void *start_cur = shine_sq_cursor(&stream);

    uint32_t *sq = shine_sq_prepare(&stream);
    if (faces > 1U) {
        sq = emit_mod_header(sq, actual, false);
        for (uint32_t i = 0; i < faces - 1U; ++i) {
            sq = shine_sq_emit_modifier(sq, &points[(uint16_t)indices[0]],
                                        &points[(uint16_t)indices[1]],
                                        &points[(uint16_t)indices[2]]);
            indices += stride;
        }
    }
    sq = emit_mod_header(sq, actual, true);
    sq = shine_sq_emit_modifier(sq, &points[(uint16_t)indices[0]],
                                &points[(uint16_t)indices[1]],
                                &points[(uint16_t)indices[2]]);
    stream.sq = sq;
    ninja_close_stream(actual, &stream);
    if (out_start) {
        *out_start = start_cur;
    }
    if (out_bytes) {
        *out_bytes = need_packets * 32U;
    }
    return true;
}

/* A verified CNK_CO_P3 program and its six coordinate bounds share one
 * cache line. Only long, diagonal volumes need a second, oriented box. */
typedef struct {
    uint32_t header;
    uint16_t faces;
    uint8_t count, box;
    float low[3], high[3];
} ModelVolume;

typedef struct {
    float x, y, z, xx, xz, yy, zx, zz;
} ModelBox;

_Static_assert(sizeof(ModelVolume) == 32 && sizeof(ModelBox) == 32,
               "modifier bounds must fit one SH-4 line");

/* Skater shadow contour & extrusion renderer. */
struct ProjectedShadow {
    _Alignas(32) ModVertex rings[3 * CAP_POINTS];
    unsigned count;
    ShineExtrusion shape;
    shz_vec3_t delta, tip;
    const Float *points, *light;
};

#if SHINE_SCENERY
/* These indices describe immutable connectivity. Classification still runs
 * on the current posed vertices and light. */
typedef struct {
    uint16_t first;
    uint8_t count, points, length, strips;
} ShadowJoint;

#include "shine_contours.inc"
#endif

ProjectedShadow *shadow_project_extrusion(const float *points, int count,
                                          const float *light, float length)
{
    static ProjectedShadow s_extrusion;
    if (!is_main_screen() ||
        (_nj_control_3d_flag_ &
         (NJD_CONTROL_3D_MODEL_CLIP | CTRL3D_TRANS_MODIFIER)) ||
        count < 1 || count > CAP_POINTS) {
        return NULL;
    }
    const ShineProjection view = {_nj_screen_.dist * _nj_scr_aspect_x_,
                                  _nj_screen_.dist * _nj_scr_aspect_y_,
                                  _nj_screen_.cx, _nj_screen_.cy};
    shz_vec3_t ray = shz_vec3_scale(shine_load3(light), length);
    s_extrusion.count = (unsigned)count;
    s_extrusion.delta =
        shz_vec3_init(view.scale_x * ray.x, view.scale_y * ray.y, ray.z);
    s_extrusion.points = points;
    s_extrusion.light = light;
    s_extrusion.shape = shine_pvr_extrusion(&view, points, (unsigned)count, ray,
                                            (float *)s_extrusion.rings);
    return (s_extrusion.shape == SHINE_EXTRUSION_CLIP) ? NULL : &s_extrusion;
}

static inline float clamp_scr(float v, float hi)
{
    return (v < -2.0F) ? -2.0F : ((v > hi) ? hi : v);
}

enum { SHADOW_APEX = -1 };

static int choose_shadow_split(ProjectedShadow *shadow, unsigned faces,
                               unsigned extra, unsigned first,
                               bool compiled_untrimmed)
{
    unsigned count = shadow->count;
    if (first >= count) {
        return 0;
    }
    const ModVertex *rings = shadow->rings;
    float x0 = clamp_scr(rings[first].x, 642.0F);
    float y0 = clamp_scr(rings[first].y, 482.0F);
    float x1 = clamp_scr(rings[count + first].x, 642.0F);
    float y1 = clamp_scr(rings[count + first].y, 482.0F);
    float dx = shz_fabsf(x1 - x0), dy = shz_fabsf(y1 - y0);

    unsigned opp = first + (count >> 1);
    if (opp >= count) {
        opp -= count;
    }
    float ox0 = clamp_scr(rings[opp].x, 642.0F);
    float oy0 = clamp_scr(rings[opp].y, 482.0F);
    float ox1 = clamp_scr(rings[count + opp].x, 642.0F);
    float oy1 = clamp_scr(rings[count + opp].y, 482.0F);
    float dx2 = shz_fabsf(ox1 - ox0), dy2 = shz_fabsf(oy1 - oy0);
    if (dx2 * dy2 > dx * dy) {
        dx = dx2;
        dy = dy2;
        x0 = ox0;
        y0 = oy0;
    }
    int split = 0;
    if (dx >= 96.0F && dy >= 96.0F && dx * dy >= 24.0F * 32.0F * 32.0F) {
        uint32_t room = ninja_opaque_modifier_room();
        if (s_ground.phase == GROUND_DRAW && count <= SHINE_CONTOUR_POINTS &&
            dx * dy >= 72.0F * 32.0F * 32.0F &&
            room >= (2U * (faces + 2U * extra) + 4U) * 32U) {
            split = 2;
        } else if (room >= (2U * (faces + extra) + 4U) * 32U) {
            split = 1;
        }
    }
    if (compiled_untrimmed &&
        shine_pvr_extrusion_fan((const float *)rings, count, shadow->delta,
                                320.0F, 240.0F, &shadow->tip)) {
        /* Expected touched tiles for a randomly aligned d-pixel interval
         * are 1+d/32. Compare a single clipped triangle with two per
         * layer. A distant apex can cost more than the split sides. */
        float ax = shz_fabsf(clamp_scr(shadow->tip.x, 642.0F) - x0);
        float ay = shz_fabsf(clamp_scr(shadow->tip.y, 482.0F) - y0);
        float k = (float)(split + 1);
        /* The apex needs one face, the sides need 2*k. Favour the
         * smaller list within six tile references per saved face.
         * Both estimates are multiplied by k to avoid a divide. */
        float saved = 6.0F * 32.0F * 32.0F * k * (2.0F * k - 1.0F);
        if (k * (ax + 32.0F) * (ay + 32.0F) <
            2.0F * (dx + 32.0F * k) * (dy + 32.0F * k) + saved) {
            return SHADOW_APEX;
        }
    }
    return split;
}

static bool submit_shadow_contour(ProjectedShadow *shadow, const Sint16 *first,
                                  unsigned faces, unsigned extra, int split,
                                  bool compiled_untrimmed)
{
    ModVertex *rings = shadow->rings;
    unsigned count = shadow->count;
    bool fan = (split == 2) && compiled_untrimmed &&
               shine_pvr_corner_fan((float *)rings, count, shadow->delta,
                                    320.0F, 240.0F, &shadow->tip);
    unsigned caps = faces - extra;
    bool apex = split == SHADOW_APEX;
    unsigned total =
        apex ? caps + extra / 2U
             : faces + (fan ? (extra / 2U) : ((unsigned)split * extra));
    uint32_t need_packets = 2U * total + (total > 1U ? 2U : 1U);

    ShineHwList actual;
    ShineSqStream *stream =
        ninja_model_stream(SHINE_HW_LIST_OPAQUE_MOD, need_packets, &actual);
    if (!stream) {
        return false;
    }

    if (fan) {
        shine_pvr_quarter_extrusion((float *)rings, count);
    } else if (split == 2) {
        shine_pvr_trisect_extrusion((float *)rings, count,
                                    !(s_ground.joint_ordinal & 1U));
    } else if (split == 1) {
        shine_pvr_bisect_extrusion((float *)rings, count);
    }

    _nj_draw_polygon_ += (Int)(3U * total);
    _nj_calc_polygon_ += (Int)(3U * total);

    uint32_t *sq = shine_sq_prepare(stream);
    if (total > 1U) {
        sq = emit_mod_header(sq, actual, false);
    }

    const ModVertex *v = rings;
    const Sint16 *idx = first;
    for (unsigned i = 0; i < caps; ++i, idx += 3) {
        sq = shine_sq_emit_modifier(sq, &v[(uint16_t)idx[0]],
                                    &v[(uint16_t)idx[1]], &v[(uint16_t)idx[2]]);
    }

    const Sint16 *sides = first + 3U * caps;
    if (fan || apex) {
        shz_vec3_t tip = shadow->tip;
        ModVertex apex_v = {tip.x, tip.y, tip.z, 0.0F};
        const ModVertex *base = apex ? v : v + count;
        for (unsigned i = 0; i < extra; i += 2U) {
            if (apex && i + 2U == extra) {
                sq = emit_mod_header(sq, actual, true);
            }
            sq = shine_sq_emit_modifier(sq, &base[(uint16_t)sides[i]], &apex_v,
                                        &base[(uint16_t)sides[i + 1U]]);
        }
        if (fan) {
            split = 0;
        }
    }

    unsigned layers = (unsigned)(split + 1);
    const ModVertex *ring_v = v;
    for (unsigned layer = 0; layer < layers; ++layer, ring_v += count) {
        for (unsigned e = 0; e < extra; e += 2U) {
            const ModVertex *a = &ring_v[(uint16_t)sides[e]];
            const ModVertex *b = &ring_v[(uint16_t)sides[e + 1U]];
            bool last = layer + 1U == layers && e + 2U == extra;
            sq = shine_sq_emit_modifier_side(
                sq, a, b, a + count, b + count,
                last ? modifier_pcw(actual, true) : 0, 1U << 29);
        }
    }

    stream->sq = sq;
    return true;
}

static bool submit_shadow_extrusion(ProjectedShadow *shadow, const short *first,
                                    unsigned faces, unsigned extra,
                                    bool compiled)
{
    unsigned count = shadow->count;
    bool standalone = s_ground.phase != GROUND_DRAW;
    if (standalone) {
        njGetkmPointer();
    }
    _nj_calc_vertex_ += (Int)(count * 2U);
    bool open = (extra > 0U) && (shadow->shape == SHINE_EXTRUSION_OPEN);
    bool trimmed = false;
    if (open && s_ground.phase == GROUND_DRAW && s_ground.count > 0U &&
        (shadow->rings[count].y >= (float)(GROUND_EXIT_Y - 64) ||
         s_ground.spans)) {
        trimmed =
            shine_pvr_trim_extrusion((float *)shadow->rings, count,
                                     s_ground.surfaces, s_ground.count) != 0;
    }
    int split = open ? choose_shadow_split(
                           shadow, faces, extra,
                           (unsigned)(uint16_t)first[3U * (faces - extra)],
                           compiled && !trimmed)
                     : 0;
    bool ok;
    if (extra > 0U) {
        ok = submit_shadow_contour(shadow, first, faces, extra, split,
                                   compiled && !trimmed);
    } else {
        ok = emit_modifier_list_volume(SHINE_HW_LIST_OPAQUE_MOD, first,
                                       shadow->rings, faces, 3U, NULL, NULL);
        if (ok) {
            _nj_draw_polygon_ += (Int)(3U * faces);
            _nj_calc_polygon_ += (Int)(3U * faces);
        }
    }
    if (standalone) {
        njSetkmPointer();
    }
    return ok;
}

#if SHINE_SCENERY
static unsigned baked_contour(const struct Mesh *mesh, unsigned count,
                              const float *points, const float *light,
                              short *indices, unsigned far_offset,
                              unsigned *sides)
{
#if CONTOUR_JOINTS
    const CnkModel *model = (const CnkModel *)mesh;
    if (!model || !indices || !count || count > SHINE_LINK_POINTS ||
        !model->vlist || !model->plist) {
        return 0;
    }

    const Uint32 *v = (const Uint32 *)model->vlist;
    const Sint16 *p = model->plist;
    unsigned end = 2U + 3U * count;
    if ((uintptr_t)v + 4U * (end + 1U) != (uintptr_t)model ||
        v[0] != (CNK_CV | ((end - 1U) << 16)) || v[1] != count << 16 ||
        (uint16_t)v[end] != CNK_CE) {
        return 0;
    }
    unsigned index = (v[end] >> 16) ^ 0x4000U;
    if (index >= CONTOUR_JOINTS) {
        return 0;
    }
    const ShadowJoint *joint = contour_joints + index;
    if (joint->points != count ||
        (uintptr_t)p + (joint->length + 4U) * 2U != (uintptr_t)v ||
        p[0] != CNK_CO_ST || p[1] != joint->length || p[2] != joint->strips) {
        return 0;
    }

    return shine_contour_links(contour_faces + joint->first, joint->count,
                               far_offset, points, light, indices, sides);
#else
    (void)mesh;
    (void)count;
    (void)points;
    (void)light;
    (void)indices;
    (void)far_offset;
    (void)sides;
    return 0;
#endif
}

int shadow_draw_mesh_contour(ProjectedShadow *shadow, const struct Mesh *mesh,
                             short *indices)
{
    if (!shadow) {
        return 0;
    }
    unsigned sides;
    unsigned far_offset =
        shadow->shape == SHINE_EXTRUSION_CLOSED ? shadow->count : 0U;
    unsigned faces = baked_contour(mesh, shadow->count, shadow->points,
                                   shadow->light, indices, far_offset, &sides);
    if (!faces) {
        return 0;
    }
    ++s_ground.joint_ordinal;
    return submit_shadow_extrusion(shadow, indices, faces, sides, true);
}

int shadow_clipped_faces(const struct Mesh *mesh, unsigned count,
                         const float *points, const float *light,
                         short *indices)
{
    unsigned sides;
    unsigned faces =
        baked_contour(mesh, count, points, light, indices, count, &sides);
    if (!faces) {
        return 0;
    }
    /* The general renderer needs explicit triples so it can filter the far
     * cap at the viewport edges. Expand the silhouette in place from the
     * end. Clipping changes the input positions but never the adjacency. */
    short *dest = indices + 3 * faces;
    const short *edge = dest - 2 * sides;
    dest[0] = 0;
    dest[1] = CNK_CE;
    while (sides) {
        short b = *--edge, a = *--edge;
        *--dest = (short)(b + count);
        *--dest = (short)(a + count);
        *--dest = a;
        *--dest = b;
        *--dest = (short)(b + count);
        *--dest = a;
        sides -= 2;
    }
    return (int)faces;
}
#endif

int shadow_draw_extrusion(ProjectedShadow *shadow, short *indices, int faces)
{
    if (!shadow || !indices || shadow->count == 0U ||
        shadow->count > CAP_POINTS || faces < 4 || faces > MOD_MAX_FACES ||
        (faces & 1)) {
        return 0;
    }
    int count = (int)shadow->count;
    short *first = indices;
    unsigned extra = 0U;
    if (shadow->shape == SHINE_EXTRUSION_OPEN) {
        short *sides = indices, *end = indices + 3 * faces;
        while (sides < end && sides[1] < count) {
            sides += 6;
        }
        if (sides == indices || sides == end) {
            return 0;
        }
        /* Validate cap and side ring indices before compacting caller data. */
        for (const short *cap = indices; cap < sides; cap += 6) {
            if (cap[0] < 0 || cap[0] >= count || cap[1] < 0 ||
                cap[1] >= count || cap[2] < 0 || cap[2] >= count) {
                return 0;
            }
        }
        for (const short *pair = sides; pair < end; pair += 6) {
            if (pair[0] < 0 || pair[0] >= count || pair[2] < 0 ||
                pair[2] >= count) {
                return 0;
            }
        }
        extra = (unsigned)(end - sides) / 3U;
        short *edge = sides;
        for (const short *pair = sides; pair != end; pair += 6) {
            *edge++ = pair[0];
            *edge++ = pair[2];
        }
        first = sides;
        while (sides != indices) {
            sides -= 6;
            first -= 3;
            first[0] = sides[0];
            first[1] = sides[1];
            first[2] = sides[2];
            --faces;
        }
    } else {
        int limit = 2 * count;
        for (int i = 0; i < 3 * faces; ++i) {
            if (indices[i] < 0 || indices[i] >= limit) {
                return 0;
            }
        }
    }
    return submit_shadow_extrusion(shadow, first, (unsigned)faces, extra, false)
               ? 1
               : 0;
}

/* Chunk modifier volume renderer (`njCnkModDrawModel/Object/Scenery`). */
static inline unsigned mod_screen_edges(const ModVertex *v)
{
    float sum = v->x + v->y, diff = v->x - v->y;
    unsigned mask = (diff > 642.0F);
    mask = (mask << 1) | (diff < -482.0F);
    mask = (mask << 1) | (sum > 1122.0F);
    mask = (mask << 1) | (sum < -2.0F);
    mask = (mask << 1) | (v->y > 481.0F);
    mask = (mask << 1) | (v->y < -1.0F);
    mask = (mask << 1) | (v->x > 641.0F);
    return (mask << 1) | (v->x < -1.0F);
}

static Int filter_modifier_faces(const ModVertex *verts, Int count,
                                 const Sint16 **io_indices, Int faces)
{
    static Sint16 s_filtered[3 * (MOD_MAX_FACES + 1)];
    uint8_t edges[MOD_MAX_POINTS];
    if (count < 1 || count > MOD_MAX_POINTS || faces < 2 ||
        faces > MOD_MAX_FACES || !is_main_screen()) {
        return faces;
    }

    unsigned common = MOD_ALL_EDGES, any = 0U;
    for (Int i = 0; i < count; ++i) {
        if (verts[i].z <= 0.00001F || shz_fabsf(verts[i].x) >= 32768.0F ||
            shz_fabsf(verts[i].y) >= 32768.0F) {
            return faces;
        }
        unsigned code = mod_screen_edges(&verts[i]);
        edges[i] = (uint8_t)code;
        common &= code;
        any |= code;
    }

    /* Caller already verified every index is < count. */
    if (common) {
        return 0;
    }
    if (!any) {
        return faces;
    }

    const Sint16 *src = *io_indices;
    Sint16 *dst = s_filtered;
    Int outside = 0;
    const Sint16 *end = src + 3 * faces;
    for (; src < end; src += 3) {
        unsigned a = (uint16_t)src[0];
        unsigned b = (uint16_t)src[1];
        unsigned c = (uint16_t)src[2];
        if (edges[a] & edges[b] & edges[c]) {
            ++outside;
            if (src < end - 6) {
                continue;
            }
        }
        *dst++ = (Sint16)a;
        *dst++ = (Sint16)b;
        *dst++ = (Sint16)c;
    }
    if (outside == faces) {
        return 0;
    }
    Int kept = (Int)((dst - s_filtered) / 3);
    if (kept != faces) {
        *io_indices = s_filtered;
    }
    return kept;
}

/* The verified AFS triangle lists are immutable. A copied mesh, changed
 * layout or untagged buffer must retain dynamic index checks and bounds. */
static const ModelVolume *model_volume(const CnkModel *model)
{
#if SHINE_SCENERY && MODEL_VOLUMES
    if (!model || !model->vlist || !model->plist ||
        (((uintptr_t)model->vlist | (uintptr_t)model->plist) & 3U)) {
        return NULL;
    }
    const uint32_t *v = (const uint32_t *)model->vlist;
    const Sint16 *p = model->plist;
    unsigned count = v[1] >> 16;
    unsigned end = 2U + 3U * count;
    if ((uintptr_t)v + 4U * (end + 1U) != (uintptr_t)model ||
        v[1] != count << 16 || (uint16_t)v[end] != CNK_CE) {
        return NULL;
    }
    unsigned index = (v[end] >> 16) ^ 0x2000U;
    if (index >= MODEL_VOLUMES) {
        return NULL;
    }
    const ModelVolume *volume = model_volumes + index;
    unsigned size = 2U + 3U * volume->faces;
    if (volume->header != v[0] || volume->count != count ||
        (uintptr_t)p + (size + 4U) * 2U != (uintptr_t)v || p[0] != CNK_CO_P3 ||
        (uint16_t)p[1] != size || p[2] != volume->faces ||
        p[size + 2U] != CNK_CE) {
        return NULL;
    }
    return volume;
#else
    (void)model;
    return NULL;
#endif
}

static void submit_modifier(const ModVertex *base_buf, Int count,
                            const Sint16 *indices, uint32_t faces,
                            uint32_t stride, bool filter)
{
    if (filter) {
        faces = (uint32_t)filter_modifier_faces(base_buf, count, &indices,
                                                (Int)faces);
    }
    if (!faces) {
        return;
    }
    bool paired = (_nj_control_3d_flag_ & CTRL3D_TRANS_MODIFIER) != 0;
    uint32_t vcount = faces * (paired ? 6U : 3U);
    _nj_draw_polygon_ += (Int)vcount;
    _nj_calc_polygon_ += (Int)vcount;
    void *om_start = NULL;
    uint32_t om_bytes = 0U;
    if (emit_modifier_list_volume(SHINE_HW_LIST_OPAQUE_MOD, indices, base_buf,
                                  faces, stride, &om_start, &om_bytes) &&
        paired) {
        if (!ninja_tm_casters_active()) {
            ninja_mark_tm_all_tiles();
        }
        /* Reuse the OM span for TRANS_MOD when the driver can mirror it. */
        ninja_flush_stream();
        if (!shine_hw_share_trans_mod(om_start, om_bytes) &&
            !emit_modifier_list_volume(SHINE_HW_LIST_TRANS_MOD, indices,
                                       base_buf, faces, stride, NULL, NULL)) {
            shine_hw_reject_scene();
        }
    }
}

static Int mod_draw_model_with_filter(CnkModel *model, bool skip_face_filter,
                                      bool allow_ocram,
                                      const ModelVolume *volume)
{
    if (!model || !model->vlist || !model->plist) {
        return 0;
    }
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F) {
        if (njCnkModelClip(model) ||
            (!skip_face_filter &&
             scene_wall_hides_sphere(model->center.x, model->center.y,
                                     model->center.z, model->r))) {
            return 1;
        }
    }

    const Sint16 *list = (const Sint16 *)model->vlist;
    Int vheader = *list++;
    list++; /* size */
    Int offset = *list++;
    Int count = *list++;
    if (vheader != CNK_CV || count <= 0 || offset < 0 ||
        count + offset > _nj_vertex_num_) {
        return 0;
    }

    bool use_ocram =
        allow_ocram && (offset == 0) &&
        ((uint32_t)count <= NINJA_SCRATCH_BYTES / sizeof(ModVertex));
    ModVertex *base_buf = use_ocram ? (ModVertex *)(void *)ninja_scratch
                                    : (ModVertex *)(void *)_nj_vertex_buf_;
    ModVertex *dest = base_buf + offset;

    ShineProjection screen = {_nj_screen_.dist * _nj_scr_aspect_x_,
                              _nj_screen_.dist * _nj_scr_aspect_y_,
                              _nj_screen_.cx, _nj_screen_.cy};
    _nj_calc_vertex_ += count;
    Int clipped = (Int)shine_project_volume(
        &screen, (const Float *)list, (float *)dest, (size_t)count, 0.00001F);
    if (clipped >= count) {
        return 0;
    }

    const Sint16 *plist = model->plist;
    if (volume) {
        submit_modifier(base_buf, count, plist + 3, volume->faces, 3U,
                        !skip_face_filter);
        return 0;
    }
    uint32_t vlimit = use_ocram ? (uint32_t)count : (uint32_t)(offset + count);
    Sint16 header;
    while ((header = *plist++) != CNK_CE) {
        Sint16 type = header & 0xff;
        if (type < CNK_MATOFF) {
            continue;
        }
        if (type < CNK_VOLOFF) {
            Int sz = (Uint16)*plist++;
            plist += sz;
            continue;
        }
        Int sz = (Uint16)*plist++;
        if (sz < 1) {
            break;
        }
        Int faces_word = (Uint16)*plist++;
        if (type == CNK_CO_P3) {
            uint32_t faces = (uint32_t)faces_word & 0x3fffU;
            uint32_t stride = 3U + (((uint32_t)faces_word >> 14) & 3U);
            const Sint16 *indices = plist;
            bool valid = (faces > 0U) && (faces * stride <= (uint32_t)(sz - 1));
            for (uint32_t i = 0; valid && i < faces; ++i) {
                const Sint16 *tri = indices + i * stride;
                if ((uint16_t)tri[0] >= vlimit || (uint16_t)tri[1] >= vlimit ||
                    (uint16_t)tri[2] >= vlimit) {
                    valid = false;
                }
            }
            if (valid) {
                submit_modifier(base_buf, count, indices, faces, stride,
                                !skip_face_filter && stride == 3U &&
                                    offset == 0);
            }
        }
        plist += sz - 1;
        SHZ_PREFETCH(plist);
    }
    return 0;
}

static Int mod_draw_model_inner(CnkModel *model)
{
    return mod_draw_model_with_filter(model, false, false, model_volume(model));
}

static void mod_draw_object_tree(CnkObject *object)
{
    while (object) {
        Uint32 flags = object->evalflags;
        if ((flags & EVAL_UNIT_TRANSFORM) == EVAL_UNIT_TRANSFORM) {
            Int clipped = 0;
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = mod_draw_model_inner(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    mod_draw_object_tree(object->child);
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
                clipped = mod_draw_model_inner(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK) && object->child) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    mod_draw_object_tree(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    }
}

void njCnkModDrawModel(void *model)
{
    njGetkmPointer();
    mod_draw_model_inner((CnkModel *)model);
    njSetkmPointer();
}

void njCnkModDrawObject(void *object)
{
    njGetkmPointer();
    SHZ_PREFETCH(object);
    mod_draw_object_tree((CnkObject *)object);
    njSetkmPointer();
}

/* Dynamic geometry can reuse an address and both endpoints after a bank
 * change. Bounds for that case are valid only for the duration of the draw. */
static const ModelVolume *dynamic_mod_bounds(const Sint32 *vlist,
                                             ModelVolume *e)
{
    if (!vlist || ((uintptr_t)vlist & 3U)) {
        return NULL;
    }
    uint32_t w0 = (uint32_t)vlist[0];
    uint32_t w1 = (uint32_t)vlist[1];
    uint32_t count = w1 >> 16;
    if ((w0 & 0xffffU) != CNK_CV || (w1 & 0xffffU) != 0U || count < 4U ||
        count > MOD_MAX_POINTS || (w0 >> 16) != 1U + 3U * count ||
        ((uint32_t)vlist[2U + 3U * count] & 0xffffU) != CNK_CE) {
        return NULL;
    }
    const float *pts = (const float *)(vlist + 2);
    shz_vec3_t lo = shine_load3(pts);
    shz_vec3_t hi = lo;
    for (uint32_t i = 0U; i < count; ++i, pts += 3) {
        shz_vec3_t p = shine_load3(pts);
        if (!shine_pvr_tile_coordinate(p.x) ||
            !shine_pvr_tile_coordinate(p.y) ||
            !shine_pvr_tile_coordinate(p.z)) {
            return NULL;
        }
        lo = shz_vec3_minv(lo, p);
        hi = shz_vec3_maxv(hi, p);
    }

    e->low[0] = lo.x;
    e->low[1] = lo.y;
    e->low[2] = lo.z;
    e->high[0] = hi.x;
    e->high[1] = hi.y;
    e->high[2] = hi.z;
    e->box = 0;
    return e;
}

void scenery_modifier_draw(void *raw_object)
{
#ifdef DREAMCAST
    TimingPhase prev_phase = timing_begin(TIMING_MODIFIER);
#endif
    CnkObject *object = (CnkObject *)raw_object;
    if (!object) {
#ifdef DREAMCAST
        timing_end(prev_phase);
#endif
        return;
    }
    if (object->evalflags != (EVAL_UNIT_TRANSFORM | NJD_EVAL_BREAK) ||
        object->sibling || !is_main_screen() || !object->model) {
        njCnkModDrawObject(object);
#ifdef DREAMCAST
        timing_end(prev_phase);
#endif
        return;
    }

    CnkModel *model = object->model;
    ModelVolume current;
    const ModelVolume *volume = model_volume(model);
    const ModelVolume *b =
        volume ? volume : dynamic_mod_bounds(model->vlist, &current);
    bool skip_filter = false;
    if (b) {
        float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
        float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
        ShineBoxClass cls;
#if SHINE_SCENERY && MODEL_BOXES
        if (b->box) {
            const ModelBox *r = model_boxes + b->box - 1;
            cls = shine_oriented_box_classify(
                shz_vec3_init(r->x, r->y, r->z), shz_vec3_init(r->xx, 0, r->xz),
                shz_vec3_init(0, r->yy, 0), shz_vec3_init(r->zx, 0, r->zz), sx,
                sy, 320.0F, 240.0F, 32000.0F, 1.0F);
        } else
#endif
        {
            cls = shine_box_classify(b->low, b->high, sx, sy, 320.0F, 240.0F,
                                     32000.0F, 1.0F);
        }
        if (cls == SHINE_BOX_OUTSIDE) {
#ifdef DREAMCAST
            timing_end(prev_phase);
#endif
            return;
        }
        if ((cls == SHINE_BOX_INSIDE || cls == SHINE_BOX_BOUNDED) &&
            scene_wall_hides_box(b->low, b->high)) {
#ifdef DREAMCAST
            timing_end(prev_phase);
#endif
            return;
        }
        skip_filter = (cls == SHINE_BOX_INSIDE);
    }

    njGetkmPointer();
    mod_draw_model_with_filter(model, skip_filter, true, volume);
    njSetkmPointer();
#ifdef DREAMCAST
    timing_end(prev_phase);
#endif
}

/* =========================================================================
 * PART 2: 64B HARDWARE `KM_SPRITE` BATCHER, GOURAUD BATCHER & `njDrawSprite2D`
 * ========================================================================= */

static struct {
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *cursor;
    unsigned remaining;
    bool open;
    bool is_hw_sprite;
} s_sprite_batch;

static bool valid_texlist_page(int page)
{
    if (!_nj_current_texlist || !_nj_current_texlist->textures || page < 0 ||
        (Uint32)page >= _nj_current_texlist->nbTexture) {
        return false;
    }
    return ninja_texmem_from_handle(
               _nj_current_texlist->textures[page].texaddr) != NULL;
}

static inline bool finite_f32(float x)
{
    return (f2u(x) & 0x7f800000U) != 0x7f800000U;
}

void *hw_sprites_begin(int page, unsigned flat_argb, unsigned *count)
{
    if (s_sprite_batch.open || !count || *count == 0U ||
        !valid_texlist_page(page)) {
        return NULL;
    }
    njGetkmPointer();
    ShineHwList phys = (_nj_control_3d_flag_ & 0x4000U)
                           ? SHINE_HW_LIST_PUNCH_POLY
                           : SHINE_HW_LIST_TRANS_POLY;
    uint32_t room_pkts =
        ninja_list_room_packets(phys, _nj_vertex_buffer_.pCurrentPtr[phys]);
    if (room_pkts < 3U) {
        njSetkmPointer();
        shine_hw_reject_scene();
        return NULL;
    }
    unsigned want = *count;
    if (room_pkts != ~0U) {
        unsigned fit =
            (room_pkts - 1U) / 2U; /* 2 packets (64B) per KM_SPRITE! */
        if (want > fit) {
            want = fit;
        }
    }
    if (!ninja_open_stream(SHINE_HW_LIST_TRANS_POLY, 1U + 2U * want,
                           &s_sprite_batch.stream, &s_sprite_batch.actual)) {
        njSetkmPointer();
        return NULL;
    }
    *count = want;
    njSetTextureNum((Uint32)page);

    uint32_t pcw = (_nj_current_ctx_->GLOBALPARAMBUFFER & PVR_PCW_CLIP_MASK) |
                   PVR_PCW_SPRITE | PVR_PCW_GROUP_EN |
                   ((uint32_t)s_sprite_batch.actual << PVR_PCW_LIST_SHIFT) |
                   PVR_PCW_TEXTURE | PVR_PCW_UV16;
    uint32_t isp =
        (_nj_current_ctx_->ISPPARAMBUFFER &
         (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK | PVR_ISP_ZWRITE_DIS)) |
        PVR_ISP_TEXTURE | PVR_ISP_UV16;
    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    if (s_sprite_batch.actual != SHINE_HW_LIST_OPAQUE_POLY) {
        tsp |= PVR_TSP_ALPHA;
    } else {
        tsp = (tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_ALPHA)) |
              (1U << PVR_TSP_SRC_SHIFT);
    }
    uint32_t tcw = _nj_current_ctx_->TexturePARAMBUFFER;

    uint32_t *sq = shine_sq_prepare(&s_sprite_batch.stream);
    sq[0] = pcw;
    sq[1] = isp;
    sq[2] = tsp;
    s_sprite_batch.cursor =
        shine_sq_emit_header_color(sq, pcw, isp, tsp, tcw, flat_argb);
    s_sprite_batch.remaining = want;
    s_sprite_batch.is_hw_sprite = true;
    s_sprite_batch.open = true;
    return s_sprite_batch.cursor;
}

void *hw_sprite_emit(void *raw_sq, float l, float t, float r, float b, float z,
                     float u0, float v0, float u1, float v1)
{
    if (!s_sprite_batch.open || !s_sprite_batch.is_hw_sprite ||
        s_sprite_batch.remaining == 0U) {
        return s_sprite_batch.open ? (void *)s_sprite_batch.cursor : raw_sq;
    }
    if (l == r || t == b || !finite_f32(z)) {
        return s_sprite_batch.cursor;
    }
    uint32_t *out =
        mod2d_sq_reserve(&s_sprite_batch.stream, s_sprite_batch.cursor);
    Mod2dSqFloat *fout = (Mod2dSqFloat *)(void *)out;
    out[0] = SHINE_PVR_EOL;
    fout[1] = l;
    fout[2] = t;
    fout[3] = z;
    fout[4] = r;
    fout[5] = t;
    fout[6] = z;
    fout[7] = r;
    shine_pvr_commit(out);

    fout[8] = b;
    fout[9] = z;
    fout[10] = l;
    fout[11] = b;
#ifndef __sh__
    out[12] = 0U;
#endif
    out[13] = pack_uv16(u0, v0);
    out[14] = pack_uv16(u1, v0);
    out[15] = pack_uv16(u1, v1);
    shine_pvr_commit(out + 8);
    s_sprite_batch.remaining--;
    s_sprite_batch.cursor = out + 16;
    return s_sprite_batch.cursor;
}

void hw_sprites_end(void *raw_sq)
{
    if (s_sprite_batch.open) {
        uint32_t *end_sq =
            s_sprite_batch.is_hw_sprite
                ? s_sprite_batch.cursor
                : (raw_sq ? (uint32_t *)raw_sq : s_sprite_batch.cursor);
        s_sprite_batch.stream.sq = end_sq;
        ninja_close_stream(s_sprite_batch.actual, &s_sprite_batch.stream);
        s_sprite_batch.open = false;
        s_sprite_batch.is_hw_sprite = false;
        s_sprite_batch.remaining = 0U;
        s_sprite_batch.cursor = NULL;
        njSetkmPointer();
    }
}

void *sprite_batch_begin(int page, int *shared, unsigned *count)
{
    if (shared) {
        *shared = 1;
    }
    if (s_sprite_batch.open || !count || *count == 0U ||
        !valid_texlist_page(page)) {
        return NULL;
    }
    njGetkmPointer();
    ShineHwList phys = (_nj_control_3d_flag_ & 0x4000U)
                           ? SHINE_HW_LIST_PUNCH_POLY
                           : SHINE_HW_LIST_TRANS_POLY;
    uint32_t room_pkts =
        ninja_list_room_packets(phys, _nj_vertex_buffer_.pCurrentPtr[phys]);
    if (room_pkts < 5U) {
        njSetkmPointer();
        shine_hw_reject_scene();
        return NULL;
    }
    unsigned want = *count;
    if (room_pkts != ~0U) {
        unsigned fit = (room_pkts - 1U) / 4U;
        if (want > fit) {
            want = fit;
        }
    }
    if (!ninja_open_stream(SHINE_HW_LIST_TRANS_POLY, 1U + 4U * want,
                           &s_sprite_batch.stream, &s_sprite_batch.actual)) {
        njSetkmPointer();
        return NULL;
    }
    *count = want;
    njSetTextureNum((Uint32)page);

    uint32_t pcw =
        (_nj_current_ctx_->GLOBALPARAMBUFFER &
         (PVR_PCW_CLIP_MASK | PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) |
        PVR_PCW_POLYGON | PVR_PCW_GROUP_EN |
        ((uint32_t)s_sprite_batch.actual << PVR_PCW_LIST_SHIFT) |
        PVR_PCW_TEXTURE | PVR_PCW_GOURAUD;
    uint32_t isp =
        (_nj_current_ctx_->ISPPARAMBUFFER &
         (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK | PVR_ISP_ZWRITE_DIS)) |
        PVR_ISP_TEXTURE | PVR_ISP_GOURAUD;
    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    if (s_sprite_batch.actual != SHINE_HW_LIST_OPAQUE_POLY) {
        tsp |= PVR_TSP_ALPHA;
    } else {
        tsp = (tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_ALPHA)) |
              (1U << PVR_TSP_SRC_SHIFT);
    }
    uint32_t tcw = _nj_current_ctx_->TexturePARAMBUFFER;

    uint32_t *sq = shine_sq_prepare(&s_sprite_batch.stream);
    sq = shine_sq_emit_header(sq, pcw, isp, tsp, tcw);
    s_sprite_batch.cursor = sq;
    s_sprite_batch.remaining = want;
    s_sprite_batch.is_hw_sprite = false;
    s_sprite_batch.open = true;
    return sq;
}

void sprite_batch_end(void *next)
{
    hw_sprites_end(next);
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    if (!sp || !sp->tlist || !sp->tanim || n < 0) {
        return;
    }
    njGetkmPointer();
    njSetTexture(sp->tlist);
    const NJS_TEXANIM *anim = &sp->tanim[n];
    njSetTextureNum((Uint32)anim->texid);

    bool trans = (attr & NJD_SPRITE_ALPHA) != 0;
    uint32_t col = 0xffffffffU;
    if (attr & NJD_SPRITE_COLOR) {
        col = njRgbPack(&_nj_constant_material_);
    }

    float x1 = -(float)anim->cx * sp->sx;
    float x2 = ((float)anim->sx - (float)anim->cx) * sp->sx;
    float y1 = -(float)anim->cy * sp->sy;
    float y2 = ((float)anim->sy - (float)anim->cy) * sp->sy;

    float u1 = (float)anim->u1 * (1.0F / 256.0F);
    float v1 = (float)anim->v1 * (1.0F / 256.0F);
    float u2 = (float)anim->u2 * (1.0F / 256.0F);
    float v2 = (float)anim->v2 * (1.0F / 256.0F);
    if (attr & NJD_SPRITE_HFLIP) {
        float tmp = u1;
        u1 = u2;
        u2 = tmp;
    }
    if (attr & NJD_SPRITE_VFLIP) {
        float tmp = v1;
        v1 = v2;
        v2 = tmp;
    }

    float ooz = (pri < -1.0F) ? (-1.0F / pri) : 1.0F;
    float cx = sp->p.x, cy = sp->p.y;
    float px[4] = {x1, x1, x2, x2};
    float py[4] = {y1, y2, y1, y2};
    float pu[4] = {u1, u1, u2, u2};
    float pv[4] = {v1, v2, v1, v2};

    if ((attr & NJD_SPRITE_ANGLE) && sp->ang != 0) {
        shz_sincos_t sc = shz_sincosu16((uint16_t)sp->ang);
        for (int i = 0; i < 4; ++i) {
            float rx = px[i] * sc.cos - py[i] * sc.sin;
            float ry = px[i] * sc.sin + py[i] * sc.cos;
            px[i] = cx + rx;
            py[i] = cy + ry;
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            px[i] += cx;
            py[i] += cy;
        }
    }

    ShineHwList req =
        trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
    ShineSqStream stream;
    ShineHwList actual;
    if (ninja_open_stream(req, 5U, &stream, &actual)) {
        uint32_t pcw =
            (_nj_current_ctx_->GLOBALPARAMBUFFER &
             (PVR_PCW_CLIP_MASK | PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) |
            PVR_PCW_POLYGON | PVR_PCW_GROUP_EN |
            ((uint32_t)actual << PVR_PCW_LIST_SHIFT) | PVR_PCW_TEXTURE;
        uint32_t isp =
            (_nj_current_ctx_->ISPPARAMBUFFER &
             (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK | PVR_ISP_ZWRITE_DIS)) |
            PVR_ISP_TEXTURE;
        uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
        if (actual != SHINE_HW_LIST_OPAQUE_POLY) {
            tsp |= PVR_TSP_ALPHA;
        } else {
            tsp =
                (tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_ALPHA)) |
                (1U << PVR_TSP_SRC_SHIFT);
        }
        uint32_t tcw = _nj_current_ctx_->TexturePARAMBUFFER;

        uint32_t *sq = shine_sq_prepare(&stream);
        sq = shine_sq_emit_header(sq, pcw, isp, tsp, tcw);
        for (int i = 0; i < 4; ++i) {
            uint32_t cmd = (i == 3) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            sq = shine_sq_emit_vtx(sq, cmd, px[i], py[i], ooz, pu[i], pv[i],
                                   col);
        }
        stream.sq = sq;
        ninja_close_stream(actual, &stream);
    }
    njSetkmPointer();
}

/* =========================================================================
 * PART 3: IMMEDIATE 2D & 3D PRIMITIVES (`njDrawPolygon*`, `njDrawTexture*`)
 * ========================================================================= */

static bool open_imm_poly(bool trans, bool textured, bool gouraud,
                          uint32_t min_packets, ShineSqStream *stream,
                          ShineHwList *actual, uint32_t **out_sq)
{
    ShineHwList req =
        trans ? SHINE_HW_LIST_TRANS_POLY : SHINE_HW_LIST_OPAQUE_POLY;
    if (!ninja_open_stream(req, min_packets, stream, actual)) {
        return false;
    }

    uint32_t pcw =
        (_nj_current_ctx_->GLOBALPARAMBUFFER &
         (PVR_PCW_CLIP_MASK | PVR_PCW_GROUP_EN | PVR_PCW_STRIP_MASK)) |
        PVR_PCW_POLYGON | PVR_PCW_GROUP_EN |
        ((uint32_t)(*actual) << PVR_PCW_LIST_SHIFT) |
        (textured ? PVR_PCW_TEXTURE : 0U) | (gouraud ? PVR_PCW_GOURAUD : 0U);
    uint32_t isp =
        (_nj_current_ctx_->ISPPARAMBUFFER &
         (PVR_ISP_DEPTH_MASK | PVR_ISP_CULL_MASK | PVR_ISP_ZWRITE_DIS)) |
        (textured ? PVR_ISP_TEXTURE : 0U) | (gouraud ? PVR_ISP_GOURAUD : 0U);
    uint32_t tsp = _nj_current_ctx_->TSPPARAMBUFFER;
    if (!textured) {
        tsp &= ~PVR_TSP_IGNORE_ALPHA;
    }
    if (*actual != SHINE_HW_LIST_OPAQUE_POLY) {
        tsp |= PVR_TSP_ALPHA;
    } else {
        tsp = (tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK | PVR_TSP_ALPHA)) |
              (1U << PVR_TSP_SRC_SHIFT);
    }
    uint32_t tcw = textured ? _nj_current_ctx_->TexturePARAMBUFFER : 0U;

    uint32_t *sq = shine_sq_prepare(stream);
    *out_sq = shine_sq_emit_header(sq, pcw, isp, tsp, tcw);
    return true;
}

void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans)
{
    if (!polygon || count < 3) {
        return;
    }
    njGetkmPointer();
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    if (open_imm_poly(trans != 0, false, true, 1U + (uint32_t)count, &stream,
                      &actual, &sq)) {
        for (Int i = 0; i < count; ++i) {
            sq = mod2d_sq_reserve(&stream, sq);
            uint32_t cmd = (i == count - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            sq = shine_sq_emit_vtx_plain(sq, cmd, polygon[i].x, polygon[i].y,
                                         polygon[i].z, polygon[i].col);
        }
        stream.sq = sq;
        ninja_close_stream(actual, &stream);
    }
    njSetkmPointer();
}

void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag)
{
    if (!polygon || count < 3) {
        return;
    }
    njGetkmPointer();
    njSetTextureNumG((Uint32)tex);
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    if (open_imm_poly(flag != 0, true, true, 1U + (uint32_t)count, &stream,
                      &actual, &sq)) {
        for (Int i = 0; i < count; ++i) {
            sq = mod2d_sq_reserve(&stream, sq);
            uint32_t cmd = (i == count - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            sq = shine_sq_emit_vtx(sq, cmd, polygon[i].x, polygon[i].y,
                                   polygon[i].z, polygon[i].u, polygon[i].v,
                                   polygon[i].col);
        }
        stream.sq = sq;
        ninja_close_stream(actual, &stream);
    }
    njSetkmPointer();
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    if (!p || !p->p || n < 2) {
        return;
    }
    bool fill = (attr & NJD_FILL) != 0;
    if (fill && n < 3) {
        return;
    }
    enum { MAX_POLY2D = 32 };
    if (n > MAX_POLY2D) {
        n = MAX_POLY2D;
    }

    bool trans = (attr & NJD_TRANSPARENT) != 0;
    bool textured = (attr & NJD_USE_TEXTURE) != 0 && p->tex != NULL;
    float ooz = (pri < -1.0F) ? (-1.0F / pri) : 1.0F;

    njGetkmPointer();
    uint32_t edges = (n == 2) ? 1U : (uint32_t)n;
    uint32_t need = fill ? (1U + (uint32_t)n) : (1U + 4U * edges);
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    if (!open_imm_poly(trans, textured, true, need, &stream, &actual, &sq)) {
        njSetkmPointer();
        return;
    }

    if (fill) {
        /* Interleave front and back corners so any convex n-gon emits as one
         * strip. */
        int front = 0, back = n - 1;
        for (int k = 0; k < n; ++k) {
            int idx = (k & 1) ? back-- : front++;
            uint32_t cmd = (k == n - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            uint32_t col = p->col ? p->col[idx].color : 0xffffffffU;
            if (textured) {
                float u = (float)p->tex[idx].tex.u * (1.0F / 256.0F);
                float v = (float)p->tex[idx].tex.v * (1.0F / 256.0F);
                sq = shine_sq_emit_vtx(sq, cmd, p->p[idx].x, p->p[idx].y, ooz,
                                       u, v, col);
            } else {
                sq = shine_sq_emit_vtx_plain(sq, cmd, p->p[idx].x, p->p[idx].y,
                                             ooz, col);
            }
        }
    } else {
        /* 1.05px wide outline loop segments. */
        const float half_w = 0.525F;
        int edges = (n == 2) ? 1 : n;
        for (int e = 0; e < edges; ++e) {
            int a = e;
            int b = (e + 1 == n) ? 0 : (e + 1);
            float ax = p->p[a].x, ay = p->p[a].y;
            float bx = p->p[b].x, by = p->p[b].y;
            float dx = bx - ax, dy = by - ay;
            float len2 = dx * dx + dy * dy;
            float inv = (len2 > 1.0e-8F) ? shz_inv_sqrtf_fsrra(len2) : 0.0F;
            float sx = dy * inv * half_w;
            float sy = -dx * inv * half_w;
            uint32_t ca = p->col ? p->col[a].color : 0xffffffffU;
            uint32_t cb = p->col ? p->col[b].color : 0xffffffffU;
            float ua =
                textured ? (float)p->tex[a].tex.u * (1.0F / 256.0F) : 0.0F;
            float va =
                textured ? (float)p->tex[a].tex.v * (1.0F / 256.0F) : 0.0F;
            float ub =
                textured ? (float)p->tex[b].tex.u * (1.0F / 256.0F) : 0.0F;
            float vb =
                textured ? (float)p->tex[b].tex.v * (1.0F / 256.0F) : 0.0F;

            sq = shine_sq_emit_vtx(sq, SHINE_PVR_VERTEX, ax + sx, ay + sy, ooz,
                                   ua, va, ca);
            sq = shine_sq_emit_vtx(sq, SHINE_PVR_VERTEX, ax - sx, ay - sy, ooz,
                                   ua, va, ca);
            sq = shine_sq_emit_vtx(sq, SHINE_PVR_VERTEX, bx + sx, by + sy, ooz,
                                   ub, vb, cb);
            sq = shine_sq_emit_vtx(sq, SHINE_PVR_EOL, bx - sx, by - sy, ooz, ub,
                                   vb, cb);
        }
    }

    stream.sq = sq;
    ninja_close_stream(actual, &stream);
    njSetkmPointer();
}

/* 3D immediate strip & polygon projection + near-plane (`_nj_near_clip_`) clip.
 */
typedef struct {
    float vx, vy, vz;
    float sx, sy, ooz;
    float u, v;
    uint32_t col;
} Imm3DVtx;

static inline uint32_t lerp_argb_imm(uint32_t c0, uint32_t c1, float t)
{
    uint32_t f = (uint32_t)(shz_saturatef(t) * 256.0F);
    uint32_t inv = 256U - f;
    uint32_t rb = (((c0 & 0x00ff00ffU) * inv + (c1 & 0x00ff00ffU) * f) >> 8) &
                  0x00ff00ffU;
    uint32_t ag =
        (((c0 >> 8) & 0x00ff00ffU) * inv + ((c1 >> 8) & 0x00ff00ffU) * f) &
        0xff00ff00U;
    return ag | rb;
}

static uint32_t *emit_imm3d_strip(const Imm3DVtx *pts, int count, bool textured,
                                  bool any_near, ShineSqStream *stream,
                                  uint32_t *sq)
{
    if (count < 3) {
        return sq;
    }
    if (!any_near) {
        for (int i = 0; i < count; ++i) {
            sq = mod2d_sq_reserve(stream, sq);
            uint32_t cmd = (i == count - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            if (textured) {
                sq =
                    shine_sq_emit_vtx(sq, cmd, pts[i].sx, pts[i].sy, pts[i].ooz,
                                      pts[i].u, pts[i].v, pts[i].col);
            } else {
                sq = shine_sq_emit_vtx_plain(sq, cmd, pts[i].sx, pts[i].sy,
                                             pts[i].ooz, pts[i].col);
            }
        }
        return sq;
    }

    float z_near = (_nj_near_clip_ > 0.001F) ? _nj_near_clip_ : 1.0F;
    float inv_znear = 1.0F / z_near;
    float scx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float scy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx, cy = _nj_screen_.cy;

    for (int t = 0; t < count - 2; ++t) {
        /* Preserve strip winding on odd triangles! */
        const Imm3DVtx *in[3] = {
            &pts[t],
            (t & 1) ? &pts[t + 2] : &pts[t + 1],
            (t & 1) ? &pts[t + 1] : &pts[t + 2],
        };
        bool i0 = in[0]->vz > z_near;
        bool i1 = in[1]->vz > z_near;
        bool i2 = in[2]->vz > z_near;
        if (!i0 && !i1 && !i2) {
            continue;
        }
        if (i0 && i1 && i2) {
            for (int k = 0; k < 3; ++k) {
                const Imm3DVtx *v = in[k];
                uint32_t cmd = (k == 2) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
                if (textured) {
                    sq = shine_sq_emit_vtx(sq, cmd, v->sx, v->sy, v->ooz, v->u,
                                           v->v, v->col);
                } else {
                    sq = shine_sq_emit_vtx_plain(sq, cmd, v->sx, v->sy, v->ooz,
                                                 v->col);
                }
            }
            continue;
        }

        Imm3DVtx poly[4];
        int n = 0;
        for (int j = 2, i = 0; i < 3; j = i++) {
            bool j_in = in[j]->vz > z_near;
            bool i_in = in[i]->vz > z_near;
            if (j_in ^ i_in) {
                float f = (z_near - in[j]->vz) / (in[i]->vz - in[j]->vz);
                float vx = in[j]->vx + (in[i]->vx - in[j]->vx) * f;
                float vy = in[j]->vy + (in[i]->vy - in[j]->vy) * f;
                poly[n].sx = vx * scx * inv_znear + cx;
                poly[n].sy = vy * scy * inv_znear + cy;
                poly[n].ooz = inv_znear;
                poly[n].u = in[j]->u + (in[i]->u - in[j]->u) * f;
                poly[n].v = in[j]->v + (in[i]->v - in[j]->v) * f;
                poly[n].col = lerp_argb_imm(in[j]->col, in[i]->col, f);
                ++n;
            }
            if (i_in) {
                poly[n++] = *in[i];
            }
        }
        if (n < 3) {
            continue;
        }
        static const int ord3[3] = {0, 1, 2};
        static const int ord4[4] = {0, 1, 3, 2};
        const int *ord = (n == 4) ? ord4 : ord3;
        sq = mod2d_sq_reserve(stream, sq);
        for (int k = 0; k < n; ++k) {
            const Imm3DVtx *v = &poly[ord[k]];
            uint32_t cmd = (k == n - 1) ? SHINE_PVR_EOL : SHINE_PVR_VERTEX;
            if (textured) {
                sq = shine_sq_emit_vtx(sq, cmd, v->sx, v->sy, v->ooz, v->u,
                                       v->v, v->col);
            } else {
                sq = shine_sq_emit_vtx_plain(sq, cmd, v->sx, v->sy, v->ooz,
                                             v->col);
            }
        }
    }
    return sq;
}

void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    enum { MAX_P3D = 32 };
    if (!p || !p->p || n < 3) {
        return;
    }
    if (n > MAX_P3D) {
        n = MAX_P3D;
    }

    bool textured = (attr & NJD_USE_TEXTURE) != 0 && p->tex != NULL;
    bool trans = (attr & NJD_TRANSPARENT) != 0;
    float scx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float scy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    float z_near = (_nj_near_clip_ > 0.001F) ? _nj_near_clip_ : 1.0F;

    Imm3DVtx strip[MAX_P3D];
    bool any_near = false;
    bool all_far = true;
    int front = 0, back = n - 1;
    for (int k = 0; k < n; ++k) {
        int i = (k & 1) ? back-- : front++;
        shz_vec3_t v = shz_xmtrx_transform_point3(
            shz_vec3_init(p->p[i].x, p->p[i].y, p->p[i].z));
        if (v.z <= _nj_far_clip_) {
            all_far = false;
        }
        if (v.z <= z_near) {
            any_near = true;
        }
        float ooz = (v.z != 0.0F) ? (1.0F / v.z) : 1.0F;
        strip[k].vx = v.x;
        strip[k].vy = v.y;
        strip[k].vz = v.z;
        strip[k].sx = v.x * scx * ooz + cx;
        strip[k].sy = v.y * scy * ooz + cy;
        strip[k].ooz = ooz;
        strip[k].u = textured ? (float)p->tex[i].tex.u * (1.0F / 256.0F) : 0.0F;
        strip[k].v = textured ? (float)p->tex[i].tex.v * (1.0F / 256.0F) : 0.0F;
        strip[k].col = p->col ? p->col[i].color : 0xffffffffU;
    }
    if (all_far) {
        return;
    }

    njGetkmPointer();
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    uint32_t need =
        any_near ? (1U + 4U * (uint32_t)(n - 2)) : (1U + (uint32_t)n);
    if (open_imm_poly(trans, textured, true, need, &stream, &actual, &sq)) {
        sq = emit_imm3d_strip(strip, n, textured, any_near, &stream, sq);
        stream.sq = sq;
        ninja_close_stream(actual, &stream);
    }
    njSetkmPointer();
}

static Imm3DVtx *imm3d_scratch(const void *src, size_t elem_size,
                               Imm3DVtx *stack_pts, Int count)
{
    if ((size_t)count <= 64U) {
        return stack_pts;
    }
    if (!_nj_vertex_buf_ || _nj_vertex_num_ <= 0) {
        return NULL;
    }
    size_t cap =
        ((size_t)_nj_vertex_num_ * NINJA_SLOT_BYTES) / sizeof(Imm3DVtx);
    if ((size_t)count > cap) {
        return NULL;
    }
    uintptr_t dst_lo = (uintptr_t)_nj_vertex_buf_;
    uintptr_t dst_hi = dst_lo + (size_t)count * sizeof(Imm3DVtx);
    uintptr_t src_lo = (uintptr_t)src;
    uintptr_t src_hi = src_lo + (size_t)count * elem_size;
    if (src_lo < dst_hi && dst_lo < src_hi) {
        return NULL;
    }
    return (Imm3DVtx *)(void *)_nj_vertex_buf_;
}

void njDrawPolygon3DEx(NJS_POLYGON_VTX *p, Int count, Int trans)
{
    if (!p || count < 3) {
        return;
    }
    Imm3DVtx stack_pts[64];
    Imm3DVtx *pts = imm3d_scratch(p, sizeof(*p), stack_pts, count);
    if (!pts) {
        return;
    }

    float scx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float scy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    float z_near = (_nj_near_clip_ > 0.001F) ? _nj_near_clip_ : 1.0F;
    bool any_near = false;
    bool all_far = true;

    for (Int i = 0; i < count; ++i) {
        shz_vec3_t v =
            shz_xmtrx_transform_point3(shz_vec3_init(p[i].x, p[i].y, p[i].z));
        if (v.z <= _nj_far_clip_) {
            all_far = false;
        }
        if (v.z <= z_near) {
            any_near = true;
        }
        float ooz = (v.z != 0.0F) ? (1.0F / v.z) : 1.0F;
        pts[i].vx = v.x;
        pts[i].vy = v.y;
        pts[i].vz = v.z;
        pts[i].sx = v.x * scx * ooz + cx;
        pts[i].sy = v.y * scy * ooz + cy;
        pts[i].ooz = ooz;
        pts[i].u = 0.0F;
        pts[i].v = 0.0F;
        pts[i].col = p[i].col;
    }
    if (all_far) {
        return;
    }

    njGetkmPointer();
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    uint32_t need =
        any_near ? (1U + 4U * (uint32_t)(count - 2)) : (1U + (uint32_t)count);
    if (open_imm_poly(trans != 0, false, true, need, &stream, &actual, &sq)) {
        sq = emit_imm3d_strip(pts, count, false, any_near, &stream, sq);
        stream.sq = sq;
        ninja_close_stream(actual, &stream);
    }
    njSetkmPointer();
}

static struct {
    ShineSqStream stream;
    ShineHwList actual;
    uint32_t *sq;
    bool open;
} s_tex3d_ex;

void njDrawTexture3DExStart(Int trans)
{
    if (s_tex3d_ex.open) {
        return;
    }
    njGetkmPointer();
    s_tex3d_ex.open =
        open_imm_poly(trans != 0, true, true, 1U, &s_tex3d_ex.stream,
                      &s_tex3d_ex.actual, &s_tex3d_ex.sq);
}

void njDrawTexture3DExSetData(NJS_TEXTURE_VTX *p, Int count)
{
    if (!s_tex3d_ex.open || !p || count < 3) {
        return;
    }

    Imm3DVtx stack_pts[64];
    Imm3DVtx *pts = imm3d_scratch(p, sizeof(*p), stack_pts, count);
    if (!pts) {
        return;
    }

    float scx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float scy = _nj_screen_.dist * _nj_scr_aspect_y_;
    float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    float z_near = (_nj_near_clip_ > 0.001F) ? _nj_near_clip_ : 1.0F;
    bool any_near = false;
    bool all_far = true;

    for (Int i = 0; i < count; ++i) {
        shz_vec3_t v =
            shz_xmtrx_transform_point3(shz_vec3_init(p[i].x, p[i].y, p[i].z));
        if (v.z <= _nj_far_clip_) {
            all_far = false;
        }
        if (v.z <= z_near) {
            any_near = true;
        }
        float ooz = (v.z != 0.0F) ? (1.0F / v.z) : 1.0F;
        pts[i].vx = v.x;
        pts[i].vy = v.y;
        pts[i].vz = v.z;
        pts[i].sx = v.x * scx * ooz + cx;
        pts[i].sy = v.y * scy * ooz + cy;
        pts[i].ooz = ooz;
        pts[i].u = p[i].u;
        pts[i].v = p[i].v;
        pts[i].col = p[i].col;
    }
    if (all_far) {
        return;
    }

    if (s_tex3d_ex.actual != SHINE_HW_LIST_OPAQUE_POLY) {
        uint32_t need_pkts =
            any_near ? (4U * (uint32_t)(count - 2)) : (uint32_t)count;
        s_tex3d_ex.stream.sq = s_tex3d_ex.sq;
        void *cur = shine_sq_cursor(&s_tex3d_ex.stream);
        if (ninja_list_room_packets(s_tex3d_ex.actual, cur) < need_pkts) {
            ninja_cancel_stream();
            shine_hw_reject_scene();
            s_tex3d_ex.open = false;
            return;
        }
    }

    s_tex3d_ex.sq = emit_imm3d_strip(pts, count, true, any_near,
                                     &s_tex3d_ex.stream, s_tex3d_ex.sq);
}

void njDrawTexture3DExEnd(void)
{
    if (s_tex3d_ex.open) {
        s_tex3d_ex.stream.sq = s_tex3d_ex.sq;
        ninja_close_stream(s_tex3d_ex.actual, &s_tex3d_ex.stream);
        s_tex3d_ex.open = false;
    }
    njSetkmPointer();
}

void njDrawTexture3DEx(NJS_TEXTURE_VTX *p, Int count, Int trans)
{
    njDrawTexture3DExStart(trans);
    njDrawTexture3DExSetData(p, count);
    njDrawTexture3DExEnd();
}

/* =========================================================================
 * PART 4: CLEAN-ROOM VQ DEBUG FONT & TELEMETRY READOUT (`njPrint*`,
 * `readout_*`)
 * ========================================================================= */

static struct {
    uint32_t vram_offset;
    uint32_t tcw;
    uint32_t color;
    float size;
    KMVERTEXCONTEXT band_ctx;
    bool initialized;
} s_print = {
    .vram_offset = UINT32_MAX,
    .tcw = 0U,
    .color = 0xffbfbfbfU,
    .size = 8.0F,
    .initialized = false,
};

void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr)
{
    (void)attr;
    /* Initialize translucent band context (KM_ALWAYS, no Z-write, no fog). */
    __builtin_memset(&s_print.band_ctx, 0, sizeof(s_print.band_ctx));
    s_print.band_ctx.RenderState = (((KM_DSTSELECT << 1) - KM_DEPTHMODE) &
                                    ~(KM_COLORCLAMP | KM_PALETTEBANK)) |
                                   KM_STRIPLENGTH;
    s_print.band_ctx.ParamType = KM_POLYGON;
    s_print.band_ctx.ListType = KM_TRANS_POLYGON;
    s_print.band_ctx.ColorType = KM_PACKEDCOLOR;
    s_print.band_ctx.DepthMode = KM_ALWAYS;
    s_print.band_ctx.CullingMode = KM_NOCULLING;
    s_print.band_ctx.SRCBlendingMode = KM_SRCALPHA;
    s_print.band_ctx.DSTBlendingMode = KM_INVSRCALPHA;
    s_print.band_ctx.FogMode = KM_NOFOG;
    s_print.band_ctx.bZWriteDisable = TRUE;
    s_print.band_ctx.bUseAlpha = TRUE;
    ninja_rebuild_context(&s_print.band_ctx);

    s_print.color = 0xffbfbfbfU;
    s_print.size = 8.0F;

    static _Alignas(32) struct nj_debug_texture s_font_atlas;
    uint32_t upload_bytes = sizeof(s_font_atlas);
    if (texture && size < upload_bytes) {
        return;
    }

    s_print.initialized = false;
    s_print.tcw = 0U;
    if (s_print.vram_offset != UINT32_MAX) {
        shine_hw_vram_free(s_print.vram_offset);
        s_print.vram_offset = UINT32_MAX;
    }

    const void *upload_src = texture;
    if (!upload_src) {
        __builtin_memset(&s_font_atlas, 0, sizeof(s_font_atlas));
        readout_font(&s_font_atlas);
        upload_src = &s_font_atlas;
    }

    uint32_t off = shine_hw_vram_alloc(upload_bytes);
    if (off != UINT32_MAX) {
        ninja_flush_stream();
        shine_hw_vram_write(off, upload_src, upload_bytes);
        s_print.vram_offset = off;
        /* 128x128 VQ Twiddled ARGB1555 (FMT = 0). */
        s_print.tcw = PVR_TCW_VQ | ((off >> 3) & PVR_TCW_ADDR_MASK);
        s_print.initialized = true;
    }
}

void njExitPrint(void)
{
    if (s_print.vram_offset != UINT32_MAX) {
        shine_hw_vram_free(s_print.vram_offset);
        s_print.vram_offset = UINT32_MAX;
    }
    s_print.tcw = 0U;
    s_print.initialized = false;
}

void njPrintSize(Uint16 size)
{
    s_print.size = (float)size;
}

void njPrintColor(Uint32 c)
{
    s_print.color = c;
}

static void emit_font_string(float x, float y, float glyph_size, float advance,
                             uint32_t color, const char *text, uint8_t or_bit)
{
    if (!s_print.initialized || !text || !*text) {
        return;
    }

    size_t len = 0U;
    uint32_t printable = 0U;
    for (; len < 128U && text[len] != '\0'; ++len) {
        if ((uint8_t)text[len] != ' ') {
            ++printable;
        }
    }
    if (printable == 0U) {
        return;
    }

    /* Force next njSetTextureNum to reload active context TCW cleanly. */
    _nj_current_texture = (Uint32)-2;

    njGetkmPointer();
    uint32_t saved_ctrl = _nj_control_3d_flag_;
    _nj_control_3d_flag_ = 0U;
    ShineSqStream stream;
    ShineHwList actual;
    bool ok = ninja_open_stream(SHINE_HW_LIST_TRANS_POLY, 1U + 2U * printable,
                                &stream, &actual);
    _nj_control_3d_flag_ = saved_ctrl;
    if (!ok) {
        njSetkmPointer();
        return;
    }

    /* 128x128 KM_SPRITE header (depth 9.0, point filter, alpha blend). */
    uint32_t pcw = PVR_PCW_SPRITE | PVR_PCW_GROUP_EN |
                   ((uint32_t)actual << PVR_PCW_LIST_SHIFT) | PVR_PCW_TEXTURE |
                   PVR_PCW_UV16;
    uint32_t isp = (6U << PVR_ISP_DEPTH_SHIFT) | PVR_ISP_TEXTURE | PVR_ISP_UV16;
    uint32_t tsp = (4U << PVR_TSP_SRC_SHIFT) | (5U << PVR_TSP_DST_SHIFT) |
                   (2U << PVR_TSP_FOG_SHIFT) | PVR_TSP_ALPHA |
                   (3U << PVR_TSP_SHADE_SHIFT) | (4U << PVR_TSP_USIZE_SHIFT) |
                   4U;

    uint32_t *sq = shine_sq_prepare(&stream);
    sq[0] = pcw;
    sq[1] = isp;
    sq[2] = tsp;
    sq[3] = s_print.tcw;
    sq[4] = color;
    sq[5] = 0U;
    sq[6] = 0U;
    sq[7] = 0U;
    shine_pvr_commit(sq);
    sq += 8;

    static const uint16_t k_font_uv0[16] = {
        0x3a80U, 0x3d82U, 0x3e01U, 0x3e41U, 0x3e80U, 0x3ea0U, 0x3ec0U, 0x3ee0U,
        0x3f00U, 0x3f10U, 0x3f20U, 0x3f30U, 0x3f40U, 0x3f50U, 0x3f60U, 0x3f70U,
    };
    static const uint16_t k_font_uv1[16] = {
        0x3d80U, 0x3e00U, 0x3e40U, 0x3e80U, 0x3ea0U, 0x3ec0U, 0x3ee0U, 0x3f00U,
        0x3f10U, 0x3f20U, 0x3f30U, 0x3f40U, 0x3f50U, 0x3f60U, 0x3f70U, 0x3f80U,
    };
    const float text_z = 9.0F;
    const float y1 = y + glyph_size;

    for (size_t i = 0; i < len; ++i, x += advance) {
        uint8_t raw = (uint8_t)text[i];
        if (raw == ' ') {
            continue;
        }
        uint8_t ch = raw | or_bit;
        uint32_t col_i = ch & 15U;
        uint32_t row_i = ch >> 4;
        uint32_t u0_h = (uint32_t)k_font_uv0[col_i] << 16;
        uint32_t u1_h = (uint32_t)k_font_uv1[col_i] << 16;
        uint32_t v0_h = k_font_uv0[row_i];
        uint32_t v1_h = k_font_uv1[row_i];
        float x1 = x + glyph_size;
        Mod2dSqFloat *fsq = (Mod2dSqFloat *)(void *)sq;

        sq[0] = SHINE_PVR_EOL;
        fsq[1] = x;
        fsq[2] = y;
        fsq[3] = text_z;
        fsq[4] = x1;
        fsq[5] = y;
        fsq[6] = text_z;
        fsq[7] = x1;
        shine_pvr_commit(sq);

        fsq[8] = y1;
        fsq[9] = text_z;
        fsq[10] = x;
        fsq[11] = y1;
        sq[12] = 0U;
        sq[13] = u0_h | v0_h;
        sq[14] = u1_h | v0_h;
        sq[15] = u1_h | v1_h;
        shine_pvr_commit(sq + 8);
        sq += 16;
    }

    stream.sq = sq;
    ninja_close_stream(actual, &stream);
    njSetkmPointer();
}

void njPrintC(Int loc, const char *s)
{
    float x = (float)(Sint16)(loc >> 16) * s_print.size;
    float y = (float)(Sint16)loc * s_print.size;
    emit_font_string(x, y, s_print.size, s_print.size, s_print.color, s, 0U);
}

#ifdef DREAMCAST
static int print_buf_put(int c, FILE *stream)
{
    if (stream->_bufcnt <= 0) {
        stream->_ioflag1 |= _IOERR;
        return -1;
    }
    *stream->_bufptr++ = (unsigned char)c;
    stream->_bufcnt--;
    return (unsigned char)c;
}
#endif

void njPrint(Int loc, const char *fmt, ...)
{
    if (!fmt) {
        return;
    }
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
#ifdef DREAMCAST
    FILE sink = {
        ._bufptr = (unsigned char *)buf,
        ._bufcnt = (long)(sizeof(buf) - 1U),
        ._ioflag1 = _IOWRITE,
    };
    int n = _fmtout(PRINT_TO_STREAM, print_buf_put, &sink, fmt, ap);
    *sink._bufptr = '\0';
#else
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
#endif
    va_end(ap);
    if (n > 0) {
        njPrintC(loc, buf);
    }
}

void readout_band(NJS_POINT2COL *box)
{
    KMVERTEXCONTEXT *saved_ctx = _nj_current_ctx_;
    Uint32 saved_flags = _nj_control_3d_flag_;
    _nj_current_ctx_ = &s_print.band_ctx;
    _nj_control_3d_flag_ = 0U;
    njDrawPolygon2D(box, 4, -1.0F, NJD_FILL | NJD_TRANSPARENT);
    _nj_control_3d_flag_ = saved_flags;
    _nj_current_ctx_ = saved_ctx;
}

void readout_print(int x, int y, const char *text, unsigned color)
{
    emit_font_string((float)x, (float)y, (float)READOUT_HEIGHT,
                     (float)READOUT_ADVANCE, color, text, 0x80U);
}
#else
typedef int ninja_mod2d_host_unused;
#endif
