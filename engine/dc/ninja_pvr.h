#ifndef DC_NINJA_PVR_H
#define DC_NINJA_PVR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <sg_xpt.h>
#include <kamui.h>
#include <ninja.h>
#include <shine/dc_hw.h>
#include <shine/pipeline.h>
#include <shine/pvr/occluder.h>
#include <shine/pvr/receiver.h>
#include <shine/pvr/sq.h>
#include <shine/pvr/tiles.h>
#include <shine/pvr/wall.h>

/* PowerVR2 CLX2 PCW / ISP / TSP / TCW hardware bitfields. */
#define PVR_PCW_POLYGON 0x80000000U
#define PVR_PCW_MODIFIER_POLY 0x80000000U
#define PVR_PCW_SPRITE 0xa0000000U
#define PVR_PCW_EOL 0x00000000U
#define PVR_PCW_USER_CLIP 0x20000000U
#define PVR_PCW_LIST_SHIFT 24
#define PVR_PCW_LIST_MASK 0x07000000U
#define PVR_PCW_GROUP_EN 0x00800000U
#define PVR_PCW_STRIP_SHIFT 18
#define PVR_PCW_STRIP_MASK 0x000c0000U
#define PVR_PCW_CLIP_SHIFT 16
#define PVR_PCW_CLIP_MASK 0x00030000U
#define PVR_PCW_SHADOW 0x00000080U
#define PVR_PCW_VOLUMES 0x00000040U
#define PVR_PCW_COLOR_SHIFT 4
#define PVR_PCW_COLOR_MASK 0x00000030U
#define PVR_PCW_TEXTURE 0x00000008U
#define PVR_PCW_OFFSET 0x00000004U
#define PVR_PCW_GOURAUD 0x00000002U
#define PVR_PCW_UV16 0x00000001U

#define PVR_ISP_DEPTH_SHIFT 29
#define PVR_ISP_DEPTH_MASK 0xe0000000U
#define PVR_ISP_CULL_SHIFT 27
#define PVR_ISP_CULL_MASK 0x18000000U
#define PVR_ISP_ZWRITE_DIS 0x04000000U
#define PVR_ISP_TEXTURE 0x02000000U
#define PVR_ISP_OFFSET 0x01000000U
#define PVR_ISP_GOURAUD 0x00800000U
#define PVR_ISP_UV16 0x00400000U
#define PVR_ISP_D_EXACT 0x00100000U

#define PVR_TSP_SRC_SHIFT 29
#define PVR_TSP_SRC_MASK 0xe0000000U
#define PVR_TSP_DST_SHIFT 26
#define PVR_TSP_DST_MASK 0x1c000000U
#define PVR_TSP_SRC_SEL 0x02000000U
#define PVR_TSP_DST_SEL 0x01000000U
#define PVR_TSP_FOG_SHIFT 22
#define PVR_TSP_FOG_MASK 0x00c00000U
#define PVR_TSP_CLAMP_COLOR 0x00200000U
#define PVR_TSP_ALPHA 0x00100000U
#define PVR_TSP_IGNORE_ALPHA 0x00080000U
#define PVR_TSP_FLIP_SHIFT 17
#define PVR_TSP_FLIP_MASK 0x00060000U
#define PVR_TSP_CLAMP_SHIFT 15
#define PVR_TSP_CLAMP_MASK 0x00018000U
#define PVR_TSP_FILTER_SHIFT 13
#define PVR_TSP_FILTER_MASK 0x00006000U
#define PVR_TSP_SUPERSAMPLE 0x00001000U
#define PVR_TSP_MIPMAP_D_SHIFT 8
#define PVR_TSP_MIPMAP_D_MASK 0x00000f00U
#define PVR_TSP_SHADE_SHIFT 6
#define PVR_TSP_SHADE_MASK 0x000000c0U
#define PVR_TSP_USIZE_SHIFT 3
#define PVR_TSP_USIZE_MASK 0x00000038U
#define PVR_TSP_VSIZE_MASK 0x00000007U
#define PVR_TSP_UV_MASK 0x0000003fU

#define PVR_TCW_MIPMAP 0x80000000U
#define PVR_TCW_VQ 0x40000000U
#define PVR_TCW_FMT_SHIFT 27
#define PVR_TCW_FMT_MASK 0x38000000U
#define PVR_TCW_SCAN_ORDER 0x04000000U
#define PVR_TCW_STRIDE 0x02000000U
#define PVR_TCW_PAL_SHIFT 21
#define PVR_TCW_PAL_MASK 0x07e00000U
#define PVR_TCW_ADDR_MASK 0x001fffffU

/* Shared 5,664-byte 32-byte-aligned vertex scratchpad (P1 D-cache by default,
 * or 0x7C001000 OCRAM under SHINE_OCRAM). */
#define NINJA_SCRATCH_BYTES ((uint32_t)sizeof(ShineWorkspace))
extern ShineWorkspace shine_ocram_work;
#define ninja_scratch ((uint8_t *)(void *)&shine_ocram_work)

/* Shared Ninja / PowerVR runtime globals defined in ninja_pvr.c and
 * ninja_tex.c. */
extern NJS_SCREEN _nj_screen_;
extern Float _nj_scr_aspect_x_;
extern Float _nj_scr_aspect_y_;
extern Float _nj_near_clip_;
extern Float _nj_far_clip_;
extern NJS_POINT2 _nj_2d_clip_[2];
extern Uint32 _nj_control_3d_flag_;
extern Uint32 _nj_constant_attr_and_;
extern Uint32 _nj_constant_attr_or_;
extern NJS_ARGB _nj_constant_material_;
extern Uint32 _nj_cnk_blend_mode_;
extern NJS_VERTEX_BUF *_nj_vertex_buf_;
extern Int _nj_vertex_num_;
extern Int _nj_calc_vertex_;
extern Int _nj_calc_polygon_;
extern Int _nj_draw_polygon_;
extern KMVERTEXBUFFDESC _nj_vertex_buffer_;
extern KMVERTEXCONTEXT _nj_context_[NJD_CONTEXT_MAX];
extern KMVERTEXCONTEXT *_nj_current_ctx_;
extern Uint32 _nj_sq_base_;
extern NJS_TEXLIST *_nj_current_texlist;
extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
extern Uint32 _nj_current_texture;
extern Uint32 _nj_current_texture_bank;
extern Uint32 _nj_texglobal_color_;
extern Uint32 _nj_tex_max_free_size;

/* Consumed when resolving stage materials. A handle can keep the same
 * address while its surface, reference count or VRAM offset changes. */
extern bool ninja_texture_bindings_dirty;

/* Resolve an `NJS_TEXNAME.texaddr` handle back to its `NJS_TEXMEMLIST *` slot.
 * Validates table membership and slot alignment on both SH-4 and 64-bit host.
 */
static inline __attribute__((always_inline)) NJS_TEXMEMLIST *
ninja_texmem_from_handle(Uint32 handle)
{
    if (!_nj_texmemlist || handle == 0U || handle == 0xffffffffU) {
        return NULL;
    }
#if UINTPTR_MAX > 0xffffffffU
    uint32_t off = handle - (uint32_t)(uintptr_t)_nj_texmemlist;
    uint32_t idx = off / (uint32_t)sizeof(NJS_TEXMEMLIST);
    if (idx >= _nj_texmemsize ||
        (off % (uint32_t)sizeof(NJS_TEXMEMLIST)) != 0U) {
        return NULL;
    }
    return &_nj_texmemlist[idx];
#else
    _Static_assert(sizeof(NJS_TEXMEMLIST) == 68U,
                   "modular-inverse stride check assumes 68-byte record");
    uintptr_t base = (uintptr_t)_nj_texmemlist;
    uintptr_t h = (uintptr_t)handle;
    uint32_t off = (uint32_t)(h - base);
    uint32_t idx = (off >> 2) * 0xf0f0f0f1U;
    if (h < base || (off & 3U) != 0U || idx > 0x0f0f0f0fU ||
        idx >= _nj_texmemsize) {
        return NULL;
    }
    return (NJS_TEXMEMLIST *)h;
#endif
}

/* Sync list cursors between `_nj_vertex_buffer_.pCurrentPtr` and `shine_hw_*`,
 * and lazily complete deferred TA bank acquisition after `njRenderStart()`. */
void ninja_pull_cursors(void);
void ninja_push_cursors(void);
void ninja_ensure_ta_ready(void);

/* Per-scene foreground wall occluder; invalidated on view or matrix change. */
extern uint32_t ninja_view_epoch;
extern int32_t ninja_unit_depth;
void scene_wall_set(const ShinePvrWall *wall);
void scene_wall_clear(void);
bool scene_wall_hides_box(const float low[3], const float high[3]);
bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius);

/* Zero-P2-read TRANS_MOD shadow-receiver tile coverage tracking. */
void ninja_set_tm_casters_active(bool active);
bool ninja_tm_casters_active(void);
bool ninja_tm_tracking_needed(void);
void ninja_mark_tm_all_tiles(void);
void ninja_cover_tm_screen_rect(float left, float top, float right,
                                float bottom);
void ninja_cover_tm_receiver(ShineReceiver bounds);

/* Remaining list capacity in 32-byte TA packets (`~0U` for direct-TA lists). */
static inline uint32_t ninja_list_room_packets(ShineHwList list,
                                               const void *cursor)
{
    uint32_t bytes = shine_hw_list_room(list, cursor);
    return (bytes == UINT32_MAX) ? ~0U : (bytes >> 5);
}

/* Monotonic per-list stream epoch incremented whenever any writer opens a list.
 * Allows Toon header deduplication to detect intervening direct-TA writers! */
extern uint32_t ninja_stream_epoch[SHINE_HW_LIST_COUNT];

/* Open and close a hardware TA list for Store-Queue packet emission.
 * Applies `NJD_CONTROL_3D_USE_PUNCHTHROUGH` routing when `list` is TRANS/PUNCH.
 * Returns false if the list has insufficient capacity for `min_packets` (32B
 * each). */
bool ninja_open_stream(ShineHwList list, uint32_t min_packets,
                       ShineSqStream *out_stream, ShineHwList *actual_list);
void ninja_close_stream(ShineHwList actual_list, const ShineSqStream *stream);
/* The model writer advances stream->sq after each run. The next writer,
 * cursor synchronization or explicit flush publishes the accumulated list. */
ShineSqStream *ninja_model_stream(ShineHwList list, uint32_t bound,
                                  ShineHwList *actual);
ShineSqStream *ninja_continue_opaque(const uint32_t *cursor, uint32_t epoch);
uint32_t ninja_opaque_modifier_room(void);
bool ninja_open_bounded_stream(ShineHwList list, uint32_t bound,
                               ShineSqStream *stream, ShineHwList *actual);
void ninja_close_bounded_stream(ShineHwList list, ShineSqStream *stream);
void ninja_flush_stream(void);
void ninja_cancel_stream(void);

/* True when cheap shadows are active (single-volume PCW_SHADOW mode). */
bool ninja_cheap_shadow_enabled(void);

/* Recompute `_nj_current_ctx_` PCW / ISP / TSP / TCW after context mutations.
 */
void ninja_rebuild_context(KMVERTEXCONTEXT *ctx);

/* Release timestamp from the most recent `shine_hw_flip()`. */
uint32_t ninja_last_flip_release(uint32_t start, uint32_t end);
unsigned ninja_list_words(unsigned list);
void ninja_list_limit_fault(void);

/* Hardware 64-byte `KM_SPRITE` (`PVR_PCW_SPRITE | PVR_PCW_UV16`) batcher
 * for flat-colored unrotated HUD/UI sprite runs (50% TA packet bandwidth!). */
void *hw_sprites_begin(int page, unsigned flat_argb, unsigned *count);
void *hw_sprite_emit(void *sq, float l, float t, float r, float b, float z,
                     float u0, float v0, float u1, float v1);
void hw_sprites_end(void *sq);

/* Save and restore Ninja draw and chunk-light state across TASK_STAGE predraw.
 */
void shadow_ground_precollect(void);
void shadow_ground_finish_precollect(void);
void shadow_ground_discard_precollect(void);
void shadow_ground_invalidate_depth(void);
int shadow_ground_target(ShineOccluder **surfaces, unsigned **count,
                         unsigned *capacity, float *exit_y);
void stage_predraw_save(void);
void stage_predraw_restore(void);
void stage_predraw_apply(void);

#endif
