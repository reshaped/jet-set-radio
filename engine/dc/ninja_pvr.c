/* Ninja / Kamui bridge over Shine's CLX2 PowerVR driver (shine/dc_hw.h).
 * Owns deferred P2 list staging, scene lifecycle, wall/TM culling, and context
 * state. */
#if defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST)
#include "ninja_pvr.h"

#include <shinobi.h>
#include <sg_chain.h>
#ifdef __sh__
#include <machine.h>
#endif

/* Deferred P2 list capacities (800 KiB total; OP streams directly to
 * 0x10000000). Paired city shadows share OM's 304 KiB buffer zero-copy over Ch2
 * DMA. Shibuya's fourth mission intro alone uses 361,056 bytes of TP. */
enum {
    DEFERRED_OM_BYTES = 304U * 1024U,
    DEFERRED_TP_BYTES = 400U * 1024U,
    DEFERRED_TM_BYTES = 16U * 1024U,
    DEFERRED_PT_BYTES = 80U * 1024U,
    DEFERRED_TOTAL_BYTES = DEFERRED_OM_BYTES + DEFERRED_TP_BYTES +
                           DEFERRED_TM_BYTES + DEFERRED_PT_BYTES + 4U * 32U
};

static const uint32_t k_deferred_caps[SHINE_HW_LIST_COUNT] = {
    0U,
    DEFERRED_OM_BYTES,
    DEFERRED_TP_BYTES,
    DEFERRED_TM_BYTES,
    DEFERRED_PT_BYTES,
};

/* Core render state & screen globals referenced by game & engine units. */
NJS_SCREEN _nj_screen_;
Float _nj_scr_aspect_x_ = 1.0F;
Float _nj_scr_aspect_y_ = 1.0F;
Float _nj_near_clip_ = 1.0F;
Float _nj_far_clip_ = 60000.0F;
NJS_POINT2 _nj_2d_clip_[2];

Int _nj_frame_size_w = 640;
Int _nj_frame_size_h = 480;
Int _nj_display_mode_ = 0;
Int _nj_frame_mode_ = 0;
Int _nj_waitvsync_count = 1;
Uint32 _nj_vsync_count_ = 0;

Uint32 _nj_control_3d_flag_ = 0U;
Uint32 _nj_constant_attr_and_ = 0xffffffffU;
Uint32 _nj_constant_attr_or_ = 0U;
NJS_ARGB _nj_constant_material_ = {1.0F, 0.0F, 0.0F, 0.0F};
Uint32 _nj_cnk_blend_mode_ = 0U;

NJS_VERTEX_BUF *_nj_vertex_buf_ = NULL;
Int _nj_vertex_num_ = 0;
Int _nj_calc_vertex_ = 0;
Int _nj_calc_polygon_ = 0;
Int _nj_draw_polygon_ = 0;

static PKMDWORD s_current_ptrs[SHINE_HW_LIST_COUNT];
static PKMDWORD s_synced_ptrs[SHINE_HW_LIST_COUNT];
KMVERTEXBUFFDESC _nj_vertex_buffer_ = {.pCurrentPtr = s_current_ptrs};
uint32_t ninja_stream_epoch[SHINE_HW_LIST_COUNT];
KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];
KMVERTEXCONTEXT *_nj_current_ctx_ = &_nj_context_[0];
Uint32 _nj_ctx_color_mode_[NJD_CONTEXT_MAX];

Uint32 _nj_sq_base_ = ~0U;
Uint32 _nj_wait_vsync_in_ = 0U;
Uint32 _nj_wait_vsync_out_ = 0U;
volatile Int _nj_fatal_err_callback_ = 0;
volatile Int _nj_eor_flag_ = 0;
volatile Int _nj_eov_flag_ = 1;
volatile Int _nj_render_flag_ = 0;

Uint32 _nj_start_vertex_op = 0U;
Uint32 _nj_start_vertex_om = 0U;
Uint32 _nj_start_vertex_tp = 0U;
Uint32 _nj_start_vertex_tm = 0U;
Uint32 _nj_start_vertex_pt = 0U;

static void *s_deferred_alloc = NULL;
static bool s_cheap_shadow_on = false;
static bool s_empty_render_pending = false;
static bool s_ta_acquire_deferred = false;
static uint32_t s_last_release = 0U;
static SYCHAIN s_vsync_chain = 0;
static void (*s_vsync_user_fn)(void) = NULL;
static NJS_POINT2 s_last_user_clip[2] = {{0.0F, 0.0F}, {19.0F, 14.0F}};

static void vsync_chain_thunk(void *arg)
{
    (void)arg;
    if (s_vsync_user_fn) {
        s_vsync_user_fn();
    }
}

static ShinePvrWall s_scene_wall;
static ShineProjection s_wall_proj;
static uint32_t s_wall_view_epoch = 0U;
static ShinePvrTiles s_tm_tiles;
static bool s_tm_all_tiles = false;
static bool s_tm_casters_active = true;

static void reset_scene_culling(void)
{
    s_scene_wall.area = 0.0F;
    __builtin_memset(&s_tm_tiles, 0, sizeof(s_tm_tiles));
    s_tm_all_tiles = false;
    s_tm_casters_active = true;
    shadow_ground_discard_precollect();
}

static void apply_scene_culling(void)
{
    if (_nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F || s_tm_all_tiles) {
        shine_hw_set_trans_mod_tiles(NULL);
    } else {
        _Static_assert(sizeof(s_tm_tiles.rows) == 15U * sizeof(uint32_t),
                       "ShinePvrTiles row layout");
        shine_hw_set_trans_mod_tiles((const uint32_t *)s_tm_tiles.rows);
    }
    reset_scene_culling();
}

void scene_wall_set(const ShinePvrWall *wall)
{
    if (!wall || !(wall->area > 0.0F) || _nj_screen_.w != 640.0F ||
        _nj_screen_.h != 480.0F || ninja_unit_depth != 0) {
        s_scene_wall.area = 0.0F;
        return;
    }
    s_scene_wall = *wall;
    s_wall_proj = (ShineProjection){
        _nj_screen_.dist * _nj_scr_aspect_x_,
        _nj_screen_.dist * _nj_scr_aspect_y_,
        _nj_screen_.cx,
        _nj_screen_.cy,
    };
    s_wall_view_epoch = ninja_view_epoch;
}

void scene_wall_clear(void)
{
    s_scene_wall.area = 0.0F;
}

static inline bool scene_wall_active(ShineProjection *out_proj)
{
    if (!(s_scene_wall.area > 0.0F) || ninja_unit_depth != 0 ||
        s_wall_view_epoch != ninja_view_epoch || _nj_screen_.w != 640.0F ||
        _nj_screen_.h != 480.0F || _nj_screen_.cx != s_wall_proj.cx ||
        _nj_screen_.cy != s_wall_proj.cy) {
        return false;
    }
    float sx = _nj_screen_.dist * _nj_scr_aspect_x_;
    float sy = _nj_screen_.dist * _nj_scr_aspect_y_;
    if (sx != s_wall_proj.scale_x || sy != s_wall_proj.scale_y) {
        return false;
    }
    *out_proj = s_wall_proj;
    return true;
}

bool scene_wall_hides_box(const float low[3], const float high[3])
{
    ShineProjection proj;
    if (!scene_wall_active(&proj)) {
        return false;
    }
    return shine_pvr_wall_hides(&s_scene_wall, low, high, &proj);
}

bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius)
{
    if (!(radius > 0.0F)) {
        return false;
    }
    ShineProjection proj;
    if (!scene_wall_active(&proj)) {
        return false;
    }
    const float low[3] = {cx - radius, cy - radius, cz - radius};
    const float high[3] = {cx + radius, cy + radius, cz + radius};
    return shine_pvr_wall_hides(&s_scene_wall, low, high, &proj);
}

void ninja_set_tm_casters_active(bool active)
{
    s_tm_casters_active = active;
}

bool ninja_tm_casters_active(void)
{
    return s_tm_casters_active;
}

bool ninja_tm_tracking_needed(void)
{
    return s_tm_casters_active && !s_tm_all_tiles;
}

void ninja_mark_tm_all_tiles(void)
{
    s_tm_all_tiles = true;
}

void ninja_cover_tm_screen_rect(float left, float top, float right,
                                float bottom)
{
    if (s_tm_all_tiles) {
        return;
    }
    if (_nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F ||
        !shine_pvr_cover(&s_tm_tiles, left, top, right, bottom)) {
        s_tm_all_tiles = true;
    }
}

void ninja_cover_tm_receiver(ShineReceiver bounds)
{
    if (s_tm_all_tiles) {
        return;
    }
    if (_nj_screen_.w != 640.0F || _nj_screen_.h != 480.0F) {
        s_tm_all_tiles = true;
        return;
    }
    ShineProjection view = {
        _nj_screen_.dist * _nj_scr_aspect_x_,
        _nj_screen_.dist * _nj_scr_aspect_y_,
        _nj_screen_.cx,
        _nj_screen_.cy,
    };
    if (!shine_pvr_receiver_cover(&s_tm_tiles, &view, bounds)) {
        s_tm_all_tiles = true;
    }
}

static uint32_t encode_uv_size(uint32_t dim)
{
    switch (dim) {
    case 8U:
        return 0U;
    case 16U:
        return 1U;
    case 32U:
        return 2U;
    case 64U:
        return 3U;
    case 128U:
        return 4U;
    case 256U:
        return 5U;
    case 512U:
        return 6U;
    case 1024U:
        return 7U;
    default:
        return 0U;
    }
}

static void apply_blend_src(uint32_t mode, uint32_t *tsp)
{
    switch (mode) {
    case KM_BOTHINVSRCALPHA:
        *tsp = (*tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
               (5U << PVR_TSP_SRC_SHIFT) | (4U << PVR_TSP_DST_SHIFT);
        break;
    case KM_BOTHSRCALPHA:
        *tsp = (*tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
               (4U << PVR_TSP_SRC_SHIFT) | (5U << PVR_TSP_DST_SHIFT);
        break;
    case KM_DESTALPHA:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (6U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_DESTCOLOR:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (2U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_INVDESTALPHA:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (7U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_INVDESTCOLOR:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (3U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_INVSRCALPHA:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (5U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_SRCALPHA:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (4U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_ONE:
        *tsp = (*tsp & ~PVR_TSP_SRC_MASK) | (1U << PVR_TSP_SRC_SHIFT);
        break;
    case KM_ZERO:
    default:
        *tsp &= ~PVR_TSP_SRC_MASK;
        break;
    }
}

static void apply_blend_dst(uint32_t mode, uint32_t *tsp)
{
    switch (mode) {
    case KM_BOTHINVSRCALPHA:
        *tsp = (*tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
               (5U << PVR_TSP_SRC_SHIFT) | (4U << PVR_TSP_DST_SHIFT);
        break;
    case KM_BOTHSRCALPHA:
        *tsp = (*tsp & ~(PVR_TSP_SRC_MASK | PVR_TSP_DST_MASK)) |
               (4U << PVR_TSP_SRC_SHIFT) | (5U << PVR_TSP_DST_SHIFT);
        break;
    case KM_DESTALPHA:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (6U << PVR_TSP_DST_SHIFT);
        break;
    case KM_INVDESTALPHA:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (7U << PVR_TSP_DST_SHIFT);
        break;
    case KM_INVSRCALPHA:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (5U << PVR_TSP_DST_SHIFT);
        break;
    case KM_INVSRCCOLOR:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (3U << PVR_TSP_DST_SHIFT);
        break;
    case KM_SRCALPHA:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (4U << PVR_TSP_DST_SHIFT);
        break;
    case KM_SRCCOLOR:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (2U << PVR_TSP_DST_SHIFT);
        break;
    case KM_ONE:
        *tsp = (*tsp & ~PVR_TSP_DST_MASK) | (1U << PVR_TSP_DST_SHIFT);
        break;
    case KM_ZERO:
    default:
        *tsp &= ~PVR_TSP_DST_MASK;
        break;
    }
}

static inline void rebuild_context_masked(KMVERTEXCONTEXT *ctx,
                                          uint32_t changes)
{
    static const uint32_t filter_codes[4] = {0U, 2U, 1U, 3U};
    uint32_t isp = ctx->ISPPARAMBUFFER;
    uint32_t tsp = ctx->TSPPARAMBUFFER;
    uint32_t tcw = ctx->TexturePARAMBUFFER;
    uint32_t pcw = ctx->GLOBALPARAMBUFFER;

    if (changes & KM_DEPTHMODE) {
        isp = (isp & ~PVR_ISP_DEPTH_MASK) |
              (((uint32_t)ctx->DepthMode & 7U) << PVR_ISP_DEPTH_SHIFT);
    }
    if (changes & KM_CULLINGMODE) {
        isp = (isp & ~PVR_ISP_CULL_MASK) |
              (((uint32_t)ctx->CullingMode & 3U) << PVR_ISP_CULL_SHIFT);
    }
    if (changes & KM_ZWRITEDISABLE) {
        if (ctx->bZWriteDisable) {
            isp |= PVR_ISP_ZWRITE_DIS;
        } else {
            isp &= ~PVR_ISP_ZWRITE_DIS;
        }
    }
    if (changes & KM_SHADINGMODE) {
        uint32_t tex = ((uint32_t)ctx->ShadingMode >> 1) & 1U;
        uint32_t gouraud = (uint32_t)ctx->ShadingMode & 1U;
        isp = (isp & ~(PVR_ISP_TEXTURE | PVR_ISP_GOURAUD)) |
              (tex ? PVR_ISP_TEXTURE : 0U) | (gouraud ? PVR_ISP_GOURAUD : 0U);
        pcw = (pcw & ~(PVR_PCW_TEXTURE | PVR_PCW_GOURAUD)) |
              (tex ? PVR_PCW_TEXTURE : 0U) | (gouraud ? PVR_PCW_GOURAUD : 0U);
    }
    if (changes & KM_USESPECULAR) {
        if (ctx->bUseSpecular) {
            isp |= PVR_ISP_OFFSET;
            pcw |= PVR_PCW_OFFSET;
        } else {
            isp &= ~PVR_ISP_OFFSET;
            pcw &= ~PVR_PCW_OFFSET;
        }
    }
    if (changes & KM_UVFORMAT) {
        if (ctx->UVFormat) {
            isp |= PVR_ISP_UV16;
            pcw |= PVR_PCW_UV16;
        } else {
            isp &= ~PVR_ISP_UV16;
            pcw &= ~PVR_PCW_UV16;
        }
    }
    if (changes & KM_DCALCEXACT) {
        if (ctx->bDCalcExact) {
            isp |= PVR_ISP_D_EXACT;
        } else {
            isp &= ~PVR_ISP_D_EXACT;
        }
    }

    if (changes & KM_SRCBLENDINGMODE) {
        apply_blend_src((uint32_t)ctx->SRCBlendingMode, &tsp);
    }
    if (changes & KM_DSTBLENDINGMODE) {
        apply_blend_dst((uint32_t)ctx->DSTBlendingMode, &tsp);
    }
    if (changes & KM_SRCSELECT) {
        tsp = ctx->bSRCSel ? (tsp | PVR_TSP_SRC_SEL) : (tsp & ~PVR_TSP_SRC_SEL);
    }
    if (changes & KM_DSTSELECT) {
        tsp = ctx->bDSTSel ? (tsp | PVR_TSP_DST_SEL) : (tsp & ~PVR_TSP_DST_SEL);
    }
    if (changes & KM_FOGMODE) {
        tsp = (tsp & ~PVR_TSP_FOG_MASK) |
              (((uint32_t)ctx->FogMode & 3U) << PVR_TSP_FOG_SHIFT);
    }
    if (changes & KM_COLORCLAMP) {
        tsp = ctx->bColorClamp ? (tsp | PVR_TSP_CLAMP_COLOR)
                               : (tsp & ~PVR_TSP_CLAMP_COLOR);
    }
    if (changes & KM_USEALPHA) {
        tsp = ctx->bUseAlpha ? (tsp | PVR_TSP_ALPHA) : (tsp & ~PVR_TSP_ALPHA);
    }
    if (changes & KM_IGNORETEXTUREALPHA) {
        tsp = ctx->bIgnoreTextureAlpha ? (tsp | PVR_TSP_IGNORE_ALPHA)
                                       : (tsp & ~PVR_TSP_IGNORE_ALPHA);
    }
    if (changes & KM_CLAMPUV) {
        tsp = (tsp & ~PVR_TSP_CLAMP_MASK) |
              (((uint32_t)ctx->ClampUV & 3U) << PVR_TSP_CLAMP_SHIFT);
    }
    if (changes & KM_FLIPUV) {
        tsp = (tsp & ~PVR_TSP_FLIP_MASK) |
              (((uint32_t)ctx->FlipUV & 3U) << PVR_TSP_FLIP_SHIFT);
    }
    if (changes & KM_FILTERMODE) {
        tsp = (tsp & ~PVR_TSP_FILTER_MASK) |
              (filter_codes[(uint32_t)ctx->FilterMode & 3U]
               << PVR_TSP_FILTER_SHIFT);
    }
    if (changes & KM_SUPERSAMPLE) {
        tsp = ctx->bSuperSample ? (tsp | PVR_TSP_SUPERSAMPLE)
                                : (tsp & ~PVR_TSP_SUPERSAMPLE);
    }
    if (changes & KM_MIPMAPDADJUST) {
        uint32_t d = (uint32_t)ctx->MipMapAdjust & 15U;
        if (!d) {
            d = 4U;
        }
        tsp = (tsp & ~PVR_TSP_MIPMAP_D_MASK) | (d << PVR_TSP_MIPMAP_D_SHIFT);
    }
    if (changes & KM_TEXTURESHADINGMODE) {
        tsp = (tsp & ~PVR_TSP_SHADE_MASK) |
              (((uint32_t)ctx->TextureShadingMode & 3U) << PVR_TSP_SHADE_SHIFT);
    }

    if ((changes & (KM_SHADINGMODE | KM_PARAMTYPE | KM_PALETTEBANK)) &&
        ((uint32_t)ctx->ShadingMode >> 1) == 1U &&
        ctx->pTextureSurfaceDesc != NULL) {
        const KMSURFACEDESC *s = ctx->pTextureSurfaceDesc;
        tsp = (tsp & ~PVR_TSP_UV_MASK) |
              (encode_uv_size((uint32_t)s->u0.Width) << PVR_TSP_USIZE_SHIFT) |
              encode_uv_size((uint32_t)s->u1.Height);
        tcw = ((s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) ? PVR_TCW_MIPMAP
                                                             : 0U) |
              ((s->fSurfaceFlags & KM_SURFACEFLAGS_VQ) ? PVR_TCW_VQ : 0U) |
              ((uint32_t)s->PixelFormat & PVR_TCW_FMT_MASK) |
              (((uint32_t)(uintptr_t)s->pSurface >> 3) & PVR_TCW_ADDR_MASK);
        uint32_t pfmt = tcw & PVR_TCW_FMT_MASK;
        if (pfmt == KM_PIXELFORMAT_PALETTIZED_4BPP ||
            pfmt == KM_PIXELFORMAT_PALETTIZED_8BPP) {
            tcw |= ((uint32_t)ctx->PaletteBank & 63U) << PVR_TCW_PAL_SHIFT;
        } else {
            if (!(s->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED)) {
                tcw |= PVR_TCW_SCAN_ORDER;
            }
            if (s->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) {
                tcw |= PVR_TCW_STRIDE;
            }
        }
    }

    if (changes & KM_PARAMTYPE) {
        pcw =
            (pcw & ~0xe0000000U) |
            ((ctx->ParamType == KM_SPRITE) ? PVR_PCW_SPRITE : PVR_PCW_POLYGON);
    }
    if (changes & KM_LISTTYPE) {
        pcw = (pcw & ~PVR_PCW_LIST_MASK) |
              (((uint32_t)ctx->ListType & 7U) << PVR_PCW_LIST_SHIFT);
    }
    pcw |= PVR_PCW_GROUP_EN;
    if (changes & KM_STRIPLENGTH) {
        pcw = (pcw & ~PVR_PCW_STRIP_MASK) |
              (((uint32_t)ctx->StripLength & 3U) << PVR_PCW_STRIP_SHIFT);
    }
    if (changes & KM_USERCLIPMODE) {
        pcw = (pcw & ~PVR_PCW_CLIP_MASK) |
              (((uint32_t)ctx->UserClipMode & 3U) << PVR_PCW_CLIP_SHIFT);
    }

    if (changes & KM_MODIFIER) {
        pcw &= ~(PVR_PCW_SHADOW | PVR_PCW_VOLUMES);
        if (ctx->SelectModifier & 1) {
            pcw |= PVR_PCW_SHADOW;
            if (!s_cheap_shadow_on) {
                pcw |= PVR_PCW_VOLUMES;
            }
        }
    }
    if (changes & KM_COLORTYPE) {
        pcw = (pcw & ~PVR_PCW_COLOR_MASK) |
              (((uint32_t)ctx->ColorType & 3U) << PVR_PCW_COLOR_SHIFT);
    }

    ctx->ISPPARAMBUFFER = isp & 0xffd00000U;
    /* The wall and the ground surfaces hide what lies behind them only
     * while depth moves toward the viewer. */
    unsigned depth = isp >> PVR_ISP_DEPTH_SHIFT;
    if (!(isp & PVR_ISP_ZWRITE_DIS) && depth != KM_GREATEREQUAL &&
        depth != KM_GREATER) {
        scene_wall_clear();
        shadow_ground_invalidate_depth();
    }
    ctx->TSPPARAMBUFFER = tsp;
    ctx->TexturePARAMBUFFER = tcw;
    ctx->GLOBALPARAMBUFFER = pcw & 0xe78f00ffU;
}

void ninja_rebuild_context(KMVERTEXCONTEXT *ctx)
{
    if (!ctx) {
        return;
    }
    rebuild_context_masked(ctx, ctx->RenderState);
}

static void init_single_context(KMVERTEXCONTEXT *ctx)
{
    __builtin_memset(ctx, 0, sizeof(*ctx));
    ctx->RenderState = (((KM_DSTSELECT << 1) - KM_DEPTHMODE) &
                        ~(KM_COLORCLAMP | KM_PALETTEBANK)) |
                       KM_STRIPLENGTH;
    ctx->ParamType = KM_POLYGON;
    ctx->ListType = KM_OPAQUE_POLYGON;
    ctx->ColorType = KM_FLOATINGCOLOR;
    ctx->UVFormat = KM_32BITUV;
    ctx->StripLength = 3;
    ctx->DepthMode = KM_GREATEREQUAL;
    ctx->CullingMode = KM_CULLSMALL;
    ctx->ScreenCoordination = KM_SCREEN;
    ctx->ShadingMode = KM_NOTEXTUREGOURAUD;
    ctx->SelectModifier = KM_NOMODIFIER;
    ctx->SRCBlendingMode = KM_SRCALPHA;
    ctx->DSTBlendingMode = KM_INVSRCALPHA;
    ctx->FogMode = KM_NOFOG;
    ctx->FilterMode = KM_POINT_SAMPLE;
    ctx->MipMapAdjust = KM_MIPMAP_D_ADJUST_1_00;
    ctx->TextureShadingMode = KM_MODULATE_ALPHA;
    ctx->fFaceColorAlpha = 1.0F;
    ctx->fFaceColorRed = 1.0F;
    ctx->fFaceColorGreen = 1.0F;
    ctx->fFaceColorBlue = 1.0F;
    ctx->fOffsetColorAlpha = 1.0F;
    ninja_rebuild_context(ctx);
}

static struct {
    bool active;
    bool borrowed;
    bool committed_once;
    bool dirty;
    ShineHwList list;
    ShineSqStream stream;
    uint32_t *cursor;
    uint32_t rem_packets;
} s_active_stream;

/* A model walk can stream many joints and material runs consecutively.
 * Hold one physical binding until the next writer, list switch or public
 * cursor boundary. The limit is in SQ space. Deferred storage is contiguous
 * within one QACR area and does not wrap. */
static struct {
    ShineSqStream stream;
    ShineHwList list;
    uintptr_t limit;
    bool open;
} s_model;

/* Only allocate when a deferred estimate does not fit. Ordinary submissions
 * write through SQ directly, with no permanent staging arena. */
static void *s_spill_allocation;
static uint32_t *s_spill;

static void release_spill(void)
{
    if (s_spill_allocation) {
        syFree(s_spill_allocation);
        s_spill_allocation = NULL;
        s_spill = NULL;
    }
}

static inline void finish_models(void)
{
    if (s_model.open) {
        s_model.open = false;
        ninja_close_bounded_stream(s_model.list, &s_model.stream);
    }
}

void ninja_flush_stream(void)
{
    finish_models();
    if (s_active_stream.borrowed) {
        release_spill();
    }
    s_active_stream.borrowed = false;
    if (!s_active_stream.active) {
        return;
    }
    ShineHwList list = s_active_stream.list;
    uint32_t *cur = s_active_stream.cursor;
    bool dirty = s_active_stream.dirty;
    s_active_stream.active = false;
    s_active_stream.committed_once = false;
    s_active_stream.dirty = false;
    if (dirty) {
        if (list == SHINE_HW_LIST_OPAQUE_POLY) {
            shine_hw_mark_opaque_written();
        } else {
            shine_hw_list_commit(list, cur);
            s_synced_ptrs[list] = (PKMDWORD)cur;
        }
    }
}

void ninja_cancel_stream(void)
{
    s_model.open = false;
    release_spill();
    s_active_stream.borrowed = false;
    ninja_flush_stream();
}

void ninja_pull_cursors(void)
{
    ninja_flush_stream();
    for (unsigned i = 0; i < SHINE_HW_LIST_COUNT; ++i) {
        PKMDWORD p = (PKMDWORD)shine_hw_list_cursor((ShineHwList)i);
        _nj_vertex_buffer_.pCurrentPtr[i] = p;
        s_synced_ptrs[i] = p;
        ninja_stream_epoch[i]++;
    }
    _nj_start_vertex_op = (Uint32)(uintptr_t)_nj_vertex_buffer_.pCurrentPtr[0];
    _nj_start_vertex_om = (Uint32)(uintptr_t)_nj_vertex_buffer_.pCurrentPtr[1];
    _nj_start_vertex_tp = (Uint32)(uintptr_t)_nj_vertex_buffer_.pCurrentPtr[2];
    _nj_start_vertex_tm = (Uint32)(uintptr_t)_nj_vertex_buffer_.pCurrentPtr[3];
    _nj_start_vertex_pt = (Uint32)(uintptr_t)_nj_vertex_buffer_.pCurrentPtr[4];
}

static void clear_published_cursors(void)
{
    release_spill();
    s_model.open = false;
    s_active_stream.active = false;
    s_active_stream.borrowed = false;
    s_active_stream.committed_once = false;
    s_active_stream.dirty = false;
    for (unsigned i = 0; i < SHINE_HW_LIST_COUNT; ++i) {
        _nj_vertex_buffer_.pCurrentPtr[i] = NULL;
        s_synced_ptrs[i] = NULL;
        ninja_stream_epoch[i]++;
    }
    _nj_start_vertex_op = 0U;
    _nj_start_vertex_om = 0U;
    _nj_start_vertex_tp = 0U;
    _nj_start_vertex_tm = 0U;
    _nj_start_vertex_pt = 0U;
}

void ninja_push_cursors(void)
{
    if (s_ta_acquire_deferred) {
        return;
    }
    ninja_flush_stream();
    for (unsigned i = 1U; i < SHINE_HW_LIST_COUNT; ++i) {
        PKMDWORD cur = _nj_vertex_buffer_.pCurrentPtr[i];
        if (!cur || cur == s_synced_ptrs[i]) {
            continue;
        }
        if (i == SHINE_HW_LIST_TRANS_MOD &&
            shine_hw_shared_trans_mod_bytes() > 0U) {
            continue;
        }
        shine_hw_list_commit((ShineHwList)i, (uint32_t *)cur);
        s_synced_ptrs[i] = cur;
    }
}

void ninja_ensure_ta_ready(void)
{
    if (s_ta_acquire_deferred) {
        s_ta_acquire_deferred = false;
        shine_hw_acquire_next_ta();
        ninja_pull_cursors();
    }
}

#define CTRL3D_USE_PUNCHTHROUGH 0x4000U

static inline ShineHwList physical_list(ShineHwList list)
{
    ShineHwList target = list;
    if (_nj_control_3d_flag_ & CTRL3D_USE_PUNCHTHROUGH) {
        if (target == SHINE_HW_LIST_TRANS_POLY) {
            target = SHINE_HW_LIST_PUNCH_POLY;
        } else if (target == SHINE_HW_LIST_PUNCH_POLY) {
            target = SHINE_HW_LIST_TRANS_POLY;
        }
    }
    return target;
}

bool ninja_open_stream(ShineHwList list, uint32_t min_packets,
                       ShineSqStream *out_stream, ShineHwList *actual_list)
{
    if ((unsigned)list >= SHINE_HW_LIST_COUNT || !out_stream || !actual_list) {
        return false;
    }
    finish_models();
    if (s_active_stream.borrowed) {
        return false;
    }
    ShineHwList target = physical_list(list);

    if (s_active_stream.active && !s_ta_acquire_deferred &&
        s_active_stream.list == target &&
        _nj_vertex_buffer_.pCurrentPtr[target] ==
            (PKMDWORD)s_active_stream.cursor) {
        bool direct = (target == SHINE_HW_LIST_OPAQUE_POLY);
        if (!direct && min_packets > s_active_stream.rem_packets) {
            uint32_t room = shine_hw_list_room(target, s_active_stream.cursor);
            if (min_packets > (room >> 5)) {
                ninja_flush_stream();
                shine_hw_reject_scene();
                return false;
            }
            s_active_stream.rem_packets = room >> 5;
        }
        if (target == SHINE_HW_LIST_TRANS_MOD && !s_tm_casters_active) {
            s_tm_all_tiles = true;
        }
        shine_sq_bind(out_stream, s_active_stream.cursor, direct);
        s_active_stream.stream = *out_stream;
        s_active_stream.borrowed = true;
        *actual_list = target;
        ninja_stream_epoch[target]++;
        return true;
    }

    ninja_flush_stream();
    ninja_ensure_ta_ready();

    uint32_t *cur = (uint32_t *)_nj_vertex_buffer_.pCurrentPtr[target];
    if (!cur) {
        cur = shine_hw_list_cursor(target);
    }
    if (!cur || ((uintptr_t)cur & 31U)) {
        return false;
    }

    bool direct = (target == SHINE_HW_LIST_OPAQUE_POLY);
    uint32_t rem_pkts = ~0U;
    if (direct) {
        if (!shine_hw_direct_opaque()) {
            return false;
        }
    } else {
        uint32_t room = shine_hw_list_room(target, cur);
        rem_pkts = room >> 5;
        if (min_packets > rem_pkts) {
            shine_hw_reject_scene();
            return false;
        }
    }

    if (target == SHINE_HW_LIST_TRANS_MOD && !s_tm_casters_active) {
        s_tm_all_tiles = true;
    }
    shine_sq_bind(out_stream, cur, direct);
    s_active_stream.active = false;
    s_active_stream.borrowed = true;
    s_active_stream.committed_once = false;
    s_active_stream.dirty = false;
    s_active_stream.list = target;
    s_active_stream.stream = *out_stream;
    s_active_stream.cursor = cur;
    s_active_stream.rem_packets = rem_pkts;
    *actual_list = target;
    ninja_stream_epoch[target]++;
    return true;
}

void ninja_close_stream(ShineHwList actual_list, const ShineSqStream *stream)
{
    uint32_t *cur = (uint32_t *)shine_sq_cursor(stream);
    _nj_vertex_buffer_.pCurrentPtr[actual_list] = (PKMDWORD)cur;
    if (s_active_stream.borrowed && s_active_stream.list == actual_list) {
        uint32_t *prev = s_active_stream.cursor;
        s_active_stream.borrowed = false;
        s_active_stream.active = true;
        s_active_stream.stream = *stream;
        s_active_stream.cursor = cur;
        if (actual_list != SHINE_HW_LIST_OPAQUE_POLY) {
            uint32_t used = (uint32_t)(((uintptr_t)cur - (uintptr_t)prev) >> 5);
            s_active_stream.rem_packets =
                (used <= s_active_stream.rem_packets)
                    ? (s_active_stream.rem_packets - used)
                    : 0U;
        }
        if (!s_active_stream.committed_once) {
            s_active_stream.committed_once = true;
            if (actual_list == SHINE_HW_LIST_OPAQUE_POLY) {
                shine_hw_mark_opaque_written();
            } else {
                shine_hw_list_commit(actual_list, cur);
                s_synced_ptrs[actual_list] = (PKMDWORD)cur;
            }
        } else if (actual_list != SHINE_HW_LIST_OPAQUE_POLY && cur != prev) {
            s_active_stream.dirty = true;
        }
        return;
    }
    if (actual_list == SHINE_HW_LIST_OPAQUE_POLY) {
        shine_hw_mark_opaque_written();
    } else {
        shine_hw_list_commit(actual_list, cur);
        s_synced_ptrs[actual_list] = (PKMDWORD)cur;
    }
}

/* Only near a deferred-list boundary, render into ordinary aligned memory
 * first. Clipping, back faces, color cuts and cached headers can reduce
 * a conservative reservation by an order of magnitude. Copy exactly the
 * packets produced, or reject without touching the list. */
static __attribute__((noinline)) bool stage_run(uint32_t bound,
                                                ShineSqStream *stream)
{
    /* Every allocation must fit into SH-4 main RAM, including alignment.
     * An invalid bound cannot wrap the Shinobi heap request. */
    if (bound < (16U * 1024U * 1024U / 32U)) {
        s_spill_allocation = syMalloc(bound * 32U + 31U);
        if (s_spill_allocation) {
            uintptr_t ptr = (uintptr_t)s_spill_allocation;
            s_spill = (uint32_t *)((ptr + 31U) & ~(uintptr_t)31U);
            stream->sq = s_spill;
            return true;
        }
    }
    ninja_cancel_stream();
    shine_hw_reject_scene();
    return false;
}

bool ninja_open_bounded_stream(ShineHwList list, uint32_t bound,
                               ShineSqStream *stream, ShineHwList *actual)
{
    if (!ninja_open_stream(list, 0, stream, actual)) {
        return false;
    }
    return bound <= s_active_stream.rem_packets || stage_run(bound, stream);
}

void ninja_close_bounded_stream(ShineHwList list, ShineSqStream *stream)
{
    if (s_spill) {
        unsigned packets = (unsigned)(stream->sq - s_spill) / 8U;
        if (packets > s_active_stream.rem_packets) {
            ninja_cancel_stream();
            shine_hw_reject_scene();
            return;
        }
        *stream = s_active_stream.stream;
        for (unsigned i = 0; i < packets; ++i) {
            stream->sq = shine_sq_emit_words(stream->sq, s_spill + 8U * i);
        }
        release_spill();
    }
    ninja_close_stream(list, stream);
}

ShineSqStream *ninja_model_stream(ShineHwList requested, uint32_t bound,
                                  ShineHwList *actual)
{
    if (s_model.open && s_model.list == physical_list(requested) && !s_spill &&
        (s_model.stream.direct_ta ||
         ((uintptr_t)s_model.stream.sq <= s_model.limit &&
          bound <= (s_model.limit - (uintptr_t)s_model.stream.sq) / 32U))) {
        *actual = s_model.list;
        ++ninja_stream_epoch[s_model.list];
        return &s_model.stream;
    }
    if (!ninja_open_bounded_stream(requested, bound, &s_model.stream, actual)) {
        return NULL;
    }
    s_model.list = *actual;
    s_model.open = true;
    s_model.limit = (uintptr_t)s_model.stream.sq +
                    (uintptr_t)s_active_stream.rem_packets * 32U;
    return &s_model.stream;
}

/* Consecutive rigid parts can keep the direct TA header and store queues.
 * A flush, list switch or intervening submission ends the run. */
ShineSqStream *ninja_continue_opaque(const uint32_t *cursor, uint32_t epoch)
{
    return s_model.open && s_model.list == SHINE_HW_LIST_OPAQUE_POLY &&
                   s_model.stream.sq == cursor &&
                   ninja_stream_epoch[SHINE_HW_LIST_OPAQUE_POLY] == epoch
               ? &s_model.stream
               : NULL;
}

uint32_t ninja_opaque_modifier_room(void)
{
    if (s_model.open && s_model.list == SHINE_HW_LIST_OPAQUE_MOD) {
        uintptr_t next = (uintptr_t)s_model.stream.sq;
        return !s_spill && next < s_model.limit ? s_model.limit - next : 0U;
    }
    return shine_hw_list_room(
        SHINE_HW_LIST_OPAQUE_MOD,
        _nj_vertex_buffer_.pCurrentPtr[SHINE_HW_LIST_OPAQUE_MOD]);
}

bool ninja_cheap_shadow_enabled(void)
{
    return s_cheap_shadow_on;
}

uint32_t ninja_last_flip_release(uint32_t start, uint32_t end)
{
    uint32_t rel = s_last_release;
    if (rel - start <= end - start) {
        return rel;
    }
    return end;
}

unsigned ninja_list_words(unsigned list)
{
    ninja_flush_stream();
    if (list >= SHINE_HW_LIST_COUNT) {
        return 0U;
    }
    if (list == SHINE_HW_LIST_OPAQUE_POLY) {
        return shine_hw_stats()->list_bytes[0] / 4U;
    }
    if (list == SHINE_HW_LIST_TRANS_MOD &&
        shine_hw_shared_trans_mod_bytes() > 0U) {
        return shine_hw_shared_trans_mod_bytes() / 4U;
    }
    uint32_t room = shine_hw_list_room((ShineHwList)list,
                                       _nj_vertex_buffer_.pCurrentPtr[list]);
    return (room <= k_deferred_caps[list])
               ? ((k_deferred_caps[list] - room) / 4U)
               : 0U;
}

static void on_hw_eor(void *arg)
{
    (void)arg;
    _nj_eor_flag_ = 0;
    _nj_render_flag_ = 1;
}

#ifdef __sh__
static void shinobi_install_level6_irq(int32_t (*isr)(void), void *ctx)
{
    (void)ctx;
    USER_VECT(0x320) = (Uint32)(uintptr_t)isr;
}

static void shinobi_remove_level6_irq(void *ctx)
{
    (void)ctx;
    USER_VECT(0x320) = (Uint32)(uintptr_t)syIntBrkRteRte;
}
#endif

static ShineHwConfig parse_display_mode(Int mode, Int frame, Int count)
{
    ShineHwConfig cfg;
    __builtin_memset(&cfg, 0, sizeof(cfg));

    uint32_t video_bits = (uint32_t)mode & 3U;
    if (video_bits == KM_VGA) {
        cfg.video = SHINE_HW_VIDEO_VGA;
    } else if (video_bits == KM_PAL) {
        cfg.video = SHINE_HW_VIDEO_PAL;
    } else {
        cfg.video = SHINE_HW_VIDEO_NTSC;
    }

    if (cfg.video == SHINE_HW_VIDEO_VGA) {
        cfg.cable = SHINE_HW_CABLE_VGA;
        cfg.width = 640U;
        cfg.height = 480U;
    } else {
#ifdef __sh__
        SYE_CBL_CABLE cbl = syCblCheckCable();
        if (cbl == SYE_CBL_CABLE_RGB) {
            cfg.cable = SHINE_HW_CABLE_RGB;
        } else if (cbl == SYE_CBL_CABLE_RESERVED) {
            cfg.cable = SHINE_HW_CABLE_RESERVED;
        } else {
            cfg.cable = SHINE_HW_CABLE_COMPOSITE;
        }
#else
        cfg.cable = SHINE_HW_CABLE_COMPOSITE;
#endif
        cfg.width = (mode & NJD_DSP_WIDTH_640) ? 640U : 320U;
        cfg.height = (mode & NJD_DSP_HEIGHT_480) ? 480U : 240U;
        cfg.interlace = (mode & KM_DSPMODE_INTERLACE) != 0;
        cfg.pseudo_noninterlace = (mode & KM_DSPMODE_PSEUDONONINTERLACE) != 0;
        if (mode & 0x40) { /* NJD_DSP_HEIGHT_EXT */
            cfg.pal_ext = true;
            uint8_t raw_r = (uint8_t)(((uint32_t)mode >> 17) & 7U);
            uint8_t r = (raw_r <= 4U) ? raw_r : 1U;
            cfg.pal_ext_ratio = r;
            static const uint16_t ext480[5] = {496U, 512U, 528U, 544U, 560U};
            cfg.height =
                (cfg.height == 240U) ? (uint16_t)(ext480[r] / 2U) : ext480[r];
        }
    }

    switch (frame) {
    case NJD_FRAMEBUFFER_MODE_RGB555:
        cfg.fb_format = SHINE_HW_FB_RGB555;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB1555:
        cfg.fb_format = SHINE_HW_FB_ARGB1555;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB888:
        cfg.fb_format = SHINE_HW_FB_RGB888;
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB8888:
        cfg.fb_format = SHINE_HW_FB_ARGB8888;
        break;
    case NJD_FRAMEBUFFER_MODE_RGB565:
    default:
        cfg.fb_format = SHINE_HW_FB_RGB565;
        break;
    }

    cfg.dither = true;
    cfg.anti_alias = (mode & NJD_DSP_ANTI) != 0;
    uint32_t vs = (count >= 2) ? (uint32_t)count : 1U;
    if (vs > 255U) {
        vs = 255U;
    }
    cfg.vsync_count = (uint8_t)vs;
    cfg.enable_ocram = false;
#ifdef __sh__
    cfg.host.install_irq = shinobi_install_level6_irq;
    cfg.host.remove_irq = shinobi_remove_level6_irq;
#endif
    return cfg;
}

static void sync_screen_globals(const ShineHwConfig *cfg)
{
    _nj_frame_size_w = cfg->width;
    _nj_frame_size_h = cfg->height;
    _nj_screen_.w = (Float)cfg->width * (cfg->anti_alias ? 2.0F : 1.0F);
    _nj_screen_.h = (Float)cfg->height;
    if (cfg->anti_alias && _nj_screen_.h == 240.0F) {
        _nj_screen_.h = 480.0F;
    }
    _nj_screen_.cx = _nj_screen_.w * 0.5F;
    _nj_screen_.cy = _nj_screen_.h * 0.5F;
    _nj_screen_.dist = 500.0F;
    _nj_scr_aspect_x_ = 1.0F;
    _nj_scr_aspect_y_ = 1.0F;
    _nj_near_clip_ = 1.0F;
    _nj_far_clip_ = 60000.0F;
    _nj_2d_clip_[0].x = 0.0F;
    _nj_2d_clip_[0].y = 0.0F;
    _nj_2d_clip_[1].x = _nj_screen_.w - 1.0F;
    _nj_2d_clip_[1].y = _nj_screen_.h - 1.0F;
    s_last_user_clip[0].x = 0.0F;
    s_last_user_clip[0].y = 0.0F;
    s_last_user_clip[1].x = (Float)((((uint32_t)_nj_screen_.w) - 1U) >> 5);
    s_last_user_clip[1].y = (Float)((((uint32_t)_nj_screen_.h) - 1U) >> 5);
}

void njInitSystem(Int mode, Int frame, Int count)
{
#ifdef __sh__
    /* Establish SH-4 single-precision ABI FPSCR (PR=0, SZ=0, FR=0, DN=1). */
    uint32_t fpscr_init = 0x00040000U;
    __asm__ volatile("lds %0, fpscr" : : "r"(fpscr_init) : "memory");
#endif
    ShineHwConfig cfg = parse_display_mode(mode, frame, count);
    if (!shine_hw_init(&cfg)) {
        clear_published_cursors();
        return;
    }
    _nj_display_mode_ = mode;
    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    shine_hw_set_eor_callback(on_hw_eor, NULL);

    sync_screen_globals(&cfg);
    _nj_control_3d_flag_ = 0U;
    _nj_vsync_count_ = 0U;
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
    _nj_render_flag_ = 0;
    _nj_eor_flag_ = 0;
    _nj_eov_flag_ = 1;
    _nj_fatal_err_callback_ = 0;
    s_cheap_shadow_on = false;
    s_empty_render_pending = false;
    s_ta_acquire_deferred = false;
    reset_scene_culling();

    for (unsigned i = 0; i < NJD_CONTEXT_MAX; ++i) {
        init_single_context(&_nj_context_[i]);
        _nj_ctx_color_mode_[i] = NJD_COLOR_MODE_NORMAL;
    }
    _nj_current_ctx_ = &_nj_context_[0];

    uint32_t free_vram = 0U;
    shine_hw_vram_stats(&free_vram, NULL, NULL);
    _nj_tex_max_free_size = free_vram;
    ninja_pull_cursors();
}

void njChangeSystem(Int mode, Int frame, Int count)
{
    ninja_flush_stream();
    ninja_ensure_ta_ready();
    ShineHwConfig cfg = parse_display_mode(mode, frame, count);
    if (!shine_hw_reconfigure(&cfg)) {
        return;
    }
    _nj_display_mode_ = mode;
    _nj_frame_mode_ = frame;
    _nj_waitvsync_count = count;
    shine_hw_set_eor_callback(on_hw_eor, NULL);
    s_empty_render_pending = false;
    s_ta_acquire_deferred = false;
    reset_scene_culling();
    sync_screen_globals(&cfg);
    ninja_pull_cursors();
}

void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt)
{
    (void)op;
    (void)om;
    (void)tp;
    (void)tm;
    (void)pt;

    ninja_flush_stream();
    ninja_ensure_ta_ready();
    if (shine_hw_scene_open()) {
        return;
    }
    void *next_alloc = syMalloc(DEFERRED_TOTAL_BYTES + 64U);
    if (!next_alloc) {
        return;
    }

    uintptr_t aligned = ((uintptr_t)next_alloc + 31U) & ~(uintptr_t)31U;
#ifdef __sh__
    /* Purge dirty P1 cache lines before aliasing staging into uncached P2. */
    for (uintptr_t p = aligned; p < aligned + DEFERRED_TOTAL_BYTES; p += 32U) {
        __asm__ volatile("ocbp @%0" : : "r"(p) : "memory");
    }
    aligned = (aligned & 0x1fffffffU) | 0xa0000000U;
#endif
    if (!shine_hw_set_list_buffers((void *)aligned, DEFERRED_TOTAL_BYTES,
                                   k_deferred_caps)) {
        syFree(next_alloc);
        return;
    }
    if (s_deferred_alloc) {
        syFree(s_deferred_alloc);
    }
    s_deferred_alloc = next_alloc;
    ninja_pull_cursors();
}

void njExitSystem(void)
{
    s_empty_render_pending = false;
    s_ta_acquire_deferred = false;
    if (s_vsync_chain) {
        syChainDeleteHandler(s_vsync_chain);
        s_vsync_chain = 0;
    }
    s_vsync_user_fn = NULL;
    reset_scene_culling();
    shine_hw_shutdown();
    clear_published_cursors();
    if (s_deferred_alloc && !shine_hw_dma_faulted()) {
        syFree(s_deferred_alloc);
        s_deferred_alloc = NULL;
    }
}

void njStopDisplay(void)
{
    shine_hw_blank_display(true);
    shine_hw_wait_vsync();
}

void njRenderStart(void)
{
    if (!s_ta_acquire_deferred) {
        ninja_push_cursors();
    }
    if (!s_ta_acquire_deferred && shine_hw_scene_open()) {
        _nj_eor_flag_ = 1;
        s_empty_render_pending = false;
        apply_scene_culling();
        shine_hw_end_scene();
        /* Defer TA bank acquisition to njFlipFrameBuffer() so wait_cb overlaps
         * collision and pose work with Ch2 DMA and rendering. */
        s_ta_acquire_deferred = true;
        clear_published_cursors();
    } else if (!s_ta_acquire_deferred) {
        /* Skip unflipped empty submits during loading so archive pumping runs
         * at full speed without overwriting the loading screen. */
        _nj_eor_flag_ = 0;
        _nj_render_flag_ = 1;
        s_empty_render_pending = true;
        reset_scene_culling();
        ninja_pull_cursors();
    }
    _nj_calc_vertex_ = 0;
    _nj_calc_polygon_ = 0;
    _nj_draw_polygon_ = 0;
}

void njFlipFrameBuffer(void)
{
    bool was_deferred = s_ta_acquire_deferred;
    s_ta_acquire_deferred = false;
    bool empty_pending = s_empty_render_pending;
    s_empty_render_pending = false;
    if (!was_deferred && shine_hw_scene_open()) {
        ninja_push_cursors();
        apply_scene_culling();
        shine_hw_end_scene();
    } else if (empty_pending && !was_deferred) {
        _nj_eor_flag_ = 1;
        apply_scene_culling();
        shine_hw_end_scene();
    }
    uint32_t tin = 0U, tout = 0U, trel = 0U;
    shine_hw_flip(&tin, &tout, &trel);
    _nj_wait_vsync_in_ = tin;
    _nj_wait_vsync_out_ = tout;
    s_last_release = trel;
    _nj_vsync_count_++;
    reset_scene_culling();
    ninja_pull_cursors();
}

void njWaitVSync(void)
{
    njRenderStart();
    njFlipFrameBuffer();
    pdExecPeripheralServer();
}

void njSetWaitVsyncCount(Int count)
{
    _nj_waitvsync_count = count;
    shine_hw_set_vsync_count((uint32_t)((count >= 2) ? count : 1));
}

void njSetVSyncFunction(void (*func)(void))
{
    if (s_vsync_chain) {
        syChainDeleteHandler(s_vsync_chain);
        s_vsync_chain = 0;
    }
    s_vsync_user_fn = func;
    if (func) {
        s_vsync_chain = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK,
                                          vsync_chain_thunk, 88U, NULL);
    }
}

/* Shinobi syChain.c Level-6 VBlank/HBlank registration entrypoints. */
KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC pCallback, PVOID pCallbackArguments)
{
    shine_hw_set_vsync_callback((ShineHwCallback)pCallback, pCallbackArguments);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC pCallback, PVOID pCallbackArguments)
{
    shine_hw_set_hsync_callback((ShineHwCallback)pCallback, pCallbackArguments);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetWaitVsyncCallback(PKMCALLBACKFUNC pCallback,
                                PVOID pCallbackArguments)
{
    shine_hw_set_wait_callback((ShineHwCallback)pCallback, pCallbackArguments);
    return KMSTATUS_SUCCESS;
}

int opaque_list_direct(void)
{
    ninja_flush_stream();
    ninja_ensure_ta_ready();
    return shine_hw_direct_opaque() ? 1 : 0;
}

void kmiFatalErrorEntry(KMDWORD err)
{
    (void)err;
    ninja_flush_stream();
    shine_hw_reject_scene();
}

void opaque_list_close(void)
{
    ninja_ensure_ta_ready();
    ninja_push_cursors();
    shine_hw_close_opaque();
    ninja_pull_cursors();
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    shine_hw_set_back_color(col1, col2, col3);
}

void njSetBorderColor(Uint32 color)
{
    shine_hw_set_border_color(color);
}

void njSetColorClamp(Uint32 max_argb, Uint32 min_argb)
{
    shine_hw_set_color_clamp(min_argb, max_argb);
}

void njSetCheapShadowMode(Int mode)
{
    if (mode < 0) {
        s_cheap_shadow_on = false;
        shine_hw_set_shadow_scale(false, (uint8_t)mode);
    } else {
        s_cheap_shadow_on = true;
        shine_hw_set_shadow_scale(true, (uint8_t)mode);
    }
    for (unsigned i = 0; i < NJD_CONTEXT_MAX; ++i) {
        if (_nj_context_[i].GLOBALPARAMBUFFER & PVR_PCW_SHADOW) {
            if (s_cheap_shadow_on) {
                _nj_context_[i].GLOBALPARAMBUFFER &= ~PVR_PCW_VOLUMES;
            } else {
                _nj_context_[i].GLOBALPARAMBUFFER |= PVR_PCW_VOLUMES;
            }
        }
    }
}

void njColorClampMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_COLORCLAMP;
    _nj_current_ctx_->bColorClamp = (mode == TRUE) ? TRUE : FALSE;
    rebuild_context_masked(_nj_current_ctx_, KM_COLORCLAMP);
}

void njPolygonCullingMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_CULLINGMODE;
    switch (mode) {
    case NJD_POLYGON_NOCULLING:
        _nj_current_ctx_->CullingMode = KM_NOCULLING;
        break;
    case NJD_POLYGON_CULLINGSMALL:
        _nj_current_ctx_->CullingMode = KM_CULLSMALL;
        break;
    case NJD_POLYGON_CULLINGACW:
        _nj_current_ctx_->CullingMode = KM_CULLCCW;
        break;
    case NJD_POLYGON_CULLINGCW:
        _nj_current_ctx_->CullingMode = KM_CULLCW;
        break;
    default:
        break;
    }
    rebuild_context_masked(_nj_current_ctx_, KM_CULLINGMODE);
}

void njColorBlendingMode(Int target, Int mode)
{
    Int km = KM_ZERO;
    switch (mode) {
    case NJD_COLOR_BLENDING_BOTHINVALPHA:
        km = KM_BOTHINVSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_BOTHSRCALPHA:
        km = KM_BOTHSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_DESTALPHA:
        km = KM_DESTALPHA;
        break;
    case NJD_COLOR_BLENDING_DESTCOLOR:
        km = KM_DESTCOLOR;
        break;
    case NJD_COLOR_BLENDING_INVDESTALPHA:
        km = KM_INVDESTALPHA;
        break;
    case NJD_COLOR_BLENDING_INVDESTCOLOR:
        km = KM_INVDESTCOLOR;
        break;
    case NJD_COLOR_BLENDING_INVSRCALPHA:
        km = KM_INVSRCALPHA;
        break;
    case NJD_COLOR_BLENDING_INVSRCCOLOR:
        km = KM_INVSRCCOLOR;
        break;
    case NJD_COLOR_BLENDING_SRCALPHA:
        km = KM_SRCALPHA;
        break;
    case NJD_COLOR_BLENDING_SRCCOLOR:
        km = KM_SRCCOLOR;
        break;
    case NJD_COLOR_BLENDING_ONE:
        km = KM_ONE;
        break;
    case NJD_COLOR_BLENDING_ZERO:
    default:
        km = KM_ZERO;
        break;
    }
    if (target == NJD_SOURCE_COLOR) {
        _nj_current_ctx_->RenderState = KM_SRCBLENDINGMODE;
        _nj_current_ctx_->SRCBlendingMode = km;
        rebuild_context_masked(_nj_current_ctx_, KM_SRCBLENDINGMODE);
    } else if (target == NJD_DESTINATION_COLOR) {
        _nj_current_ctx_->RenderState = KM_DSTBLENDINGMODE;
        _nj_current_ctx_->DSTBlendingMode = km;
        rebuild_context_masked(_nj_current_ctx_, KM_DSTBLENDINGMODE);
    } else {
        ninja_rebuild_context(_nj_current_ctx_);
    }
}

void njTextureFilterMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_FILTERMODE;
    switch (mode) {
    case NJD_TEXTUREFILTER_POINT_SAMPLE:
        _nj_current_ctx_->FilterMode = KM_POINT_SAMPLE;
        break;
    case NJD_TEXTUREFILTER_BILINEAR:
        _nj_current_ctx_->FilterMode = KM_BILINEAR;
        break;
    case NJD_TEXTUREFILTER_TRILINEAR:
        _nj_current_ctx_->FilterMode = KM_TRILINEAR_A;
        break;
    case 3:
        _nj_current_ctx_->FilterMode = KM_TRILINEAR_B;
        break;
    default:
        break;
    }
    rebuild_context_masked(_nj_current_ctx_, KM_FILTERMODE);
}

void njTextureClampMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_CLAMPUV;
    switch (mode) {
    case NJD_TEXTURECLAMP_NOCLAMP:
        _nj_current_ctx_->ClampUV = KM_NOCLAMP;
        break;
    case NJD_TEXTURECLAMP_CLAMP_V:
        _nj_current_ctx_->ClampUV = KM_CLAMP_V;
        break;
    case NJD_TEXTURECLAMP_CLAMP_U:
        _nj_current_ctx_->ClampUV = KM_CLAMP_U;
        break;
    case NJD_TEXTURECLAMP_CLAMP_UV:
        _nj_current_ctx_->ClampUV = KM_CLAMP_UV;
        break;
    default:
        break;
    }
    rebuild_context_masked(_nj_current_ctx_, KM_CLAMPUV);
}

void njTextureShadingMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_TEXTURESHADINGMODE;
    switch (mode) {
    case NJD_TEX_SHADING_MODE_DECAL:
        _nj_current_ctx_->TextureShadingMode = KM_DECAL;
        break;
    case NJD_TEX_SHADING_MODE_MODULATE:
        _nj_current_ctx_->TextureShadingMode = KM_MODULATE;
        break;
    case NJD_TEX_SHADING_MODE_DECALALPHA:
        _nj_current_ctx_->TextureShadingMode = KM_DECAL_ALPHA;
        break;
    case NJD_TEX_SHADING_MODE_MODULATEALPHA:
    default:
        _nj_current_ctx_->TextureShadingMode = KM_MODULATE_ALPHA;
        break;
    }
    rebuild_context_masked(_nj_current_ctx_, KM_TEXTURESHADINGMODE);
}

void njAlphaMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_USEALPHA;
    _nj_current_ctx_->bUseAlpha = (mode == TRUE) ? TRUE : FALSE;
    rebuild_context_masked(_nj_current_ctx_, KM_USEALPHA);
}

void njIgnoreTextureAlphaMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_IGNORETEXTUREALPHA;
    _nj_current_ctx_->bIgnoreTextureAlpha = (mode == TRUE) ? TRUE : FALSE;
    rebuild_context_masked(_nj_current_ctx_, KM_IGNORETEXTUREALPHA);
}

void njSpecularMode(Int mode)
{
    _nj_current_ctx_->RenderState = KM_USESPECULAR;
    _nj_current_ctx_->bUseSpecular = (mode == TRUE) ? TRUE : FALSE;
    rebuild_context_masked(_nj_current_ctx_, KM_USESPECULAR);
}

void njFadeDisable(void)
{
    _nj_current_ctx_->RenderState = KM_FOGMODE;
    _nj_current_ctx_->FogMode = KM_NOFOG;
    rebuild_context_masked(_nj_current_ctx_, KM_FOGMODE);
}

static uint32_t clamp_tile_coord(float v)
{
    uint32_t bits;
    __builtin_memcpy(&bits, &v, sizeof(bits));
    if ((bits & 0x7f800000U) == 0x7f800000U || v <= 0.0F) {
        return 0U;
    }
    if (v >= 63.0F) {
        return 63U;
    }
    return (uint32_t)v;
}

static void emit_user_clip_words(ShineHwList list, const uint32_t clip_words[8])
{
    ninja_ensure_ta_ready();
    finish_models();
    bool is_empty =
        (list == SHINE_HW_LIST_OPAQUE_POLY)
            ? true
            : (shine_hw_list_room(list, _nj_vertex_buffer_.pCurrentPtr[list]) ==
               k_deferred_caps[list]);

    ShineSqStream stream;
    ShineHwList actual;
    /* Do not remap through punchthrough flag when broadcasting clip packets. */
    uint32_t saved_flag = _nj_control_3d_flag_;
    _nj_control_3d_flag_ &= ~CTRL3D_USE_PUNCHTHROUGH;
    bool ok = ninja_open_stream(list, is_empty ? 2U : 1U, &stream, &actual);
    _nj_control_3d_flag_ = saved_flag;
    if (!ok) {
        return;
    }

    /* Ensure TA has seen a list-open header before USER_CLIP on any list. */
    uint32_t *sq = shine_sq_prepare(&stream);
    if (is_empty) {
        bool is_mod = (actual == SHINE_HW_LIST_OPAQUE_MOD ||
                       actual == SHINE_HW_LIST_TRANS_MOD);
        uint32_t open_pcw = 0x80000000U | ((uint32_t)actual << 24) |
                            (is_mod ? 0U : 0x00800000U);
        uint32_t open_isp = is_mod ? 0U : 0x80800000U;
        uint32_t open_tsp = is_mod ? 0U : 0x20880000U;
        sq = shine_sq_emit_header(sq, open_pcw, open_isp, open_tsp, 0U);
    }
    stream.sq = shine_sq_emit_words(sq, clip_words);
    ninja_close_stream(actual, &stream);
}

static void apply_user_clip(Int mode, NJS_POINT2 *p, bool include_modifiers)
{
    if (!p) {
        return;
    }
    uint32_t old_words[8] = {
        PVR_PCW_USER_CLIP,
        0U,
        0U,
        0U,
        clamp_tile_coord(s_last_user_clip[0].x),
        clamp_tile_coord(s_last_user_clip[0].y),
        clamp_tile_coord(s_last_user_clip[1].x),
        clamp_tile_coord(s_last_user_clip[1].y),
    };
    uint32_t new_words[8] = {
        PVR_PCW_USER_CLIP,
        0U,
        0U,
        0U,
        clamp_tile_coord(p[0].x),
        clamp_tile_coord(p[0].y),
        clamp_tile_coord(p[1].x),
        clamp_tile_coord(p[1].y),
    };
    NJS_POINT2 clamped[2] = {
        {(Float)new_words[4], (Float)new_words[5]},
        {(Float)new_words[6], (Float)new_words[7]},
    };

    for (unsigned i = 0; i < SHINE_HW_LIST_COUNT; ++i) {
        if (!include_modifiers &&
            (i == SHINE_HW_LIST_OPAQUE_MOD || i == SHINE_HW_LIST_TRANS_MOD)) {
            continue;
        }
        emit_user_clip_words((ShineHwList)i, old_words);
    }

    _nj_current_ctx_->RenderState = KM_USERCLIPMODE;
    _nj_current_ctx_->UserClipMode = mode;
    rebuild_context_masked(_nj_current_ctx_, KM_USERCLIPMODE);

    for (unsigned i = 0; i < SHINE_HW_LIST_COUNT; ++i) {
        if (!include_modifiers &&
            (i == SHINE_HW_LIST_OPAQUE_MOD || i == SHINE_HW_LIST_TRANS_MOD)) {
            continue;
        }
        emit_user_clip_words((ShineHwList)i, new_words);
    }

    s_last_user_clip[0] = clamped[0];
    s_last_user_clip[1] = clamped[1];
    if (mode == NJD_CLIP_INSIDE) {
        _nj_2d_clip_[0].x = clamped[0].x * 32.0F;
        _nj_2d_clip_[0].y = clamped[0].y * 32.0F;
        _nj_2d_clip_[1].x = clamped[1].x * 32.0F + 31.0F;
        _nj_2d_clip_[1].y = clamped[1].y * 32.0F + 31.0F;
    } else {
        _nj_2d_clip_[0].x = 0.0F;
        _nj_2d_clip_[0].y = 0.0F;
        _nj_2d_clip_[1].x = _nj_screen_.w - 1.0F;
        _nj_2d_clip_[1].y = _nj_screen_.h - 1.0F;
    }
}

void njUserClipping(Int mode, NJS_POINT2 *p)
{
    apply_user_clip(mode, p, true);
}

void sprite_clip(Int mode, NJS_POINT2 *p)
{
    apply_user_clip(mode, p, false);
}

void njInit3D(NJS_VERTEX_BUF *vbuf, Int vn)
{
    _nj_vertex_buf_ = vbuf;
    _nj_vertex_num_ = vn;
    _nj_control_3d_flag_ = 0U;
    _nj_constant_attr_and_ = 0xffffffffU;
    _nj_constant_attr_or_ = 0U;
    _nj_constant_material_.a = 255.0F;
    _nj_constant_material_.r = 0.0F;
    _nj_constant_material_.g = 0.0F;
    _nj_constant_material_.b = 0.0F;
}

void njControl3D(Uint32 flag)
{
    _nj_control_3d_flag_ = flag;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    _nj_constant_attr_and_ = and_attr;
    _nj_constant_attr_or_ = or_attr;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    if (!mat) {
        return;
    }
    _nj_constant_material_ = *mat;
}

void njGetkmPointer(void)
{
    if (s_ta_acquire_deferred) {
        ninja_ensure_ta_ready();
        return;
    }
    ninja_push_cursors();
    ninja_pull_cursors();
}

void njSetkmPointer(void)
{
    ninja_push_cursors();
}

void njMemCopy(void *dst, const void *src, Sint32 size)
{
    if (size > 0) {
        shz_memcpy(dst, src, (size_t)size);
    }
}

void njMemCopy4(void *dst, const void *src, Sint32 words)
{
    if (words > 0) {
        shz_memcpy4(dst, src, (size_t)words * 4U);
    }
}

void ninja_list_limit_fault(void)
{
    _nj_fatal_err_callback_ |= 1;
}
#else
typedef int ninja_pvr_host_unused;
#endif
