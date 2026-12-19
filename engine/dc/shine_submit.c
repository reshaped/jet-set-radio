/* Compiled SHNW world submission, material binding, and wall/TM tracking. */
#if defined(DREAMCAST) && SHINE_SCENERY
#include "ninja_pvr.h"
#include <shinobi.h>
#include <dc/render.h>
#include <dc/timing.h>
#include <string.h>
#include <sh4zam/shz_xmtrx.h>
#include <shine/pvr/wall.h>
#include "shine_cache.h"

__attribute__((noinline)) static void
cover_tm_receiver_block(const ShineWorldBlock *blk)
{
    shz_vec3_t lo = shine_load3(blk->low);
    shz_vec3_t hi = shine_load3(blk->high);
    shz_vec3_t center = shz_vec3_scale(shz_vec3_add(lo, hi), 0.5F);
    shz_vec3_t half = shz_vec3_scale(shz_vec3_sub(hi, lo), 0.5F);
    ninja_cover_tm_receiver(shine_pvr_receiver_joint(center, half));
}

__attribute__((noinline)) static int
bind(int stage, const ShineWorldMaterialDesc *m, ShinePvrHeader *out,
     uint32_t *last_key, const NJS_TEXLIST **last_list)
{
    ShinePvrHeader hdr = {m->pcw, m->isp, m->tsp_base, 0};
    if (m->tex_group == 0xffff) {
        if (!(m->flags & SHINE_WFLAG_PLAIN)) {
            return 0;
        }
        *out = hdr;
        return 1;
    }
    uint32_t key = ((uint32_t)m->tex_group << 16) | m->tex_slot;
    const NJS_TEXLIST *list;
    if (key == *last_key) {
        list = *last_list;
    } else {
        list = shine_texture_list(stage, m->tex_group, m->tex_slot);
        *last_key = key;
        *last_list = list;
    }
    if (!list || !list->textures || m->tex_index >= list->nbTexture) {
        return 0;
    }
    /* Before texture load this word can still hold a global texture ID. */
    const NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(list->textures[m->tex_index].texaddr);
    if (!tex || !(tex->texaddr & TEXMEM_LOADED) || !tex->count ||
        tex->globalIndex == 0xffffffffU || !tex->texparambuffer) {
        return 0;
    }
    hdr.tsp |= tex->tspparambuffer & 0x3fU;
    hdr.tcw = tex->texparambuffer;
    *out = hdr;
    return 1;
}

/* The SHNW descriptors are immutable for the lifetime of an attachment.
 * Keep one list mask per resolved mesh. The texture manager invalidates all
 * masks on handle changes, including a reload into the same address. */
typedef struct {
    const NJS_TEXLIST *list;
    uint32_t key;
    uint32_t seen[(SHINE_MAX_HEADERS + 31) / 32];
} Bindings;

static __attribute__((noinline)) int bind_mesh(int stage,
                                               ShineWorldScene *scene,
                                               const ShineWorldCell *cell,
                                               Bindings *b)
{
    unsigned mask = 0;
    for (unsigned l = 0; l < SHINE_WORLD_LISTS; ++l) {
        if (!cell->count[l]) {
            continue;
        }
        mask |= 1U << l;
        const uint16_t *ref = scene->refs + cell->first[l];
        for (unsigned j = 0; j < cell->count[l]; ++j) {
            unsigned m = scene->blocks[ref[j]].material;
            if (m >= scene->material_count) {
                return -SHNW_FORMAT;
            }
            uint32_t bit = 1U << (m & 31U);
            if (!(b->seen[m >> 5] & bit)) {
                if (!bind(stage, scene->material_descs + m, scene->headers + m,
                          &b->key, &b->list)) {
                    return -SHNW_TEXTURE;
                }
                b->seen[m >> 5] |= bit;
            }
        }
    }
    return mask;
}

static __attribute__((noinline)) void cover_mesh(const ShineWorldScene *scene,
                                                 const ShineWorldCell *cell)
{
    const uint16_t *ref = scene->refs + cell->first[SHINE_WLIST_TRANS];
    for (unsigned j = 0; j < cell->count[SHINE_WLIST_TRANS]; ++j) {
        const ShineWorldBlock *blk = &scene->blocks[ref[j]];
        if (scene->material_descs[blk->material].pcw & PVR_PCW_SHADOW) {
            cover_tm_receiver_block(blk);
        }
    }
}

__attribute__((noinline)) unsigned
shine_submit_ex(int stage, const ShineSelection *s, int cover_tm)
{
    _Static_assert(SHINE_MAX_BLOCKS <= UINT16_MAX, "first[] index width");
    if (!s || s->count > SHINE_MAX_BANKS) {
        return SHNW_FORMAT;
    }
    ninja_flush_stream();
    ninja_ensure_ta_ready();
    scene_wall_clear();
    static const ShineHwList lists[] = {SHINE_HW_LIST_OPAQUE_POLY,
                                        SHINE_HW_LIST_PUNCH_POLY,
                                        SHINE_HW_LIST_TRANS_POLY};
    /* Each compiled mesh owns at least one block. Select once per picture,
     * then submit each list in cell order. */
    static uint16_t meshes[SHINE_MAX_BLOCKS];
    uint16_t first[SHINE_MAX_BANKS + 1] = {0};
    shz_mat4x4_t camera;
    shz_xmtrx_store_4x4(&camera);
    ShineWorldView view = {
        .scale_x = _nj_screen_.dist * _nj_scr_aspect_x_,
        .scale_y = _nj_screen_.dist * _nj_scr_aspect_y_,
        .cx = _nj_screen_.cx,
        .cy = _nj_screen_.cy,
        .near_z = _nj_near_clip_ > 0.0F ? _nj_near_clip_ : 1.0F,
        .width = _nj_screen_.w > 0.0F ? _nj_screen_.w : 640.0F,
        .height = _nj_screen_.h > 0.0F ? _nj_screen_.h : 480.0F};

    /* Per submission, never keyed by the address of a reused stack
     * matrix. XMTRX stays on the unscaled camera until selection ends. */
    float right = view.width - view.cx, bottom = view.height - view.cy;
    /* Selection and header validation finish before preparing the
     * frame. Their scratch buffers can occupy the same cache lines. */
    union {
        struct {
            ShineSphereView spheres;
            Bindings bindings;
        } select;
        ShineWorldFrame frame;
    } work;
    work.select.spheres = shine_sphere_view(
        &camera, view.scale_x, view.scale_y, view.cx > right ? view.cx : right,
        view.cy > bottom ? view.cy : bottom, view.near_z);

    /* Validate all selected materials before the first direct packet. */
    if (ninja_texture_bindings_dirty) {
        shine_cache_forget_bindings();
        ninja_texture_bindings_dirty = false;
    }
    uint8_t mask[SHINE_MAX_BANKS] = {0};
    Bindings *bindings = &work.select.bindings;
    unsigned used = 0;
    for (unsigned i = 0; i < s->count; ++i) {
        ShineResident *bank = shine_cache_bank(s->ids[i]);
        ShineWorldScene *scene = &bank->scene;
        if (scene->cell_count > (unsigned)SHINE_MAX_BLOCKS - first[i] ||
            scene->material_count > SHINE_MAX_HEADERS) {
            return SHNW_FORMAT;
        }
        unsigned count = shine_select_meshes(
            stage, s->owner[i], bank, &work.select.spheres, meshes + first[i]);
        if (count > scene->cell_count) {
            return SHNW_FORMAT;
        }
        first[i + 1] = (uint16_t)(first[i] + count);
        TimingPhase parent = timing_begin(TIMING_MATERIALS);
        int first_bind = 1;
        for (unsigned k = first[i]; k < first[i + 1]; ++k) {
            unsigned mesh = meshes[k];
            unsigned lists = bank->bound_lists[mesh];
            if (__builtin_expect(!lists, 0)) {
                if (first_bind) {
                    first_bind = 0;
                    bindings->key = ~0U;
                    bindings->list = NULL;
                    memset(bindings->seen, 0,
                           ((scene->material_count + 31U) >> 5) *
                               sizeof(uint32_t));
                }
                int prepared =
                    bind_mesh(stage, scene, scene->cells + mesh, bindings);
                if (prepared < 0) {
                    timing_end(parent);
                    return -prepared;
                }
                lists = (unsigned)prepared;
                bank->bound_lists[mesh] = (uint8_t)lists;
            }
            mask[i] |= lists;
            /* Only the binding is persistent. Coverage follows the camera. */
            if (cover_tm && (lists & (1U << SHINE_WLIST_TRANS))) {
                cover_mesh(scene, scene->cells + mesh);
            }
        }
        timing_end(parent);
        used |= mask[i];
        if (count) {
            shine_world_scene_begin(scene);
        }
    }

    /* Reject unusable destinations before writing to the direct FIFO.
     * Exact capacity is checked again at every block. */
    for (unsigned l = 0; l < SHINE_WORLD_LISTS; ++l) {
        ShineHwList list = lists[l];
        void *cur = _nj_vertex_buffer_.pCurrentPtr[list];
        if ((used & (1U << l)) &&
            (!cur || !ninja_list_room_packets(list, cur))) {
            shine_hw_reject_scene();
            ninja_list_limit_fault();
            return SHNW_FULL;
        }
    }
    TimingPhase parent = timing_begin(TIMING_WORLD);
    if (!shine_world_frame_prepare(&work.frame, &camera, &view)) {
        timing_end(parent);
        return SHNW_FORMAT;
    }
    ShineOccluder *occluders;
    unsigned *occluder_count, occluder_capacity;
    float occluder_exit_y;
    if (shadow_ground_target(&occluders, &occluder_count, &occluder_capacity,
                             &occluder_exit_y)) {
        shine_world_frame_collect_occluders(&work.frame, occluders,
                                            occluder_count, occluder_capacity,
                                            occluder_exit_y);
    }
    ShinePvrWall local_wall = {0};
    shine_world_frame_set_wall(&work.frame, &local_wall);
    unsigned result = SHNW_DRAWN;
    unsigned begin = 0, next_cell = 0;
    shz_mat4x4_t scaled;
    uint32_t saved_ctrl3d = _nj_control_3d_flag_;
    if (stage == 3) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        shz_xmtrx_store_4x4(&scaled);
    }
    do {
        /* Interleave each animated sign right after its cell's static draws. */
        unsigned end = s->count;
        int neon = -1;
        if (stage == 3) {
            end = begin;
            while (next_cell < s->cell_count) {
                unsigned cell = s->cells[next_cell++];
                while (end < s->count && s->owner[end] == cell) {
                    ++end;
                }
                if (shine_has_neon(cell)) {
                    neon = cell;
                    break;
                }
            }
        }
        for (unsigned l = 0; l < SHINE_WORLD_LISTS; ++l) {
            if (!(used & (1U << l))) {
                continue;
            }
            ShineHwList list = lists[l];
            void *cur = _nj_vertex_buffer_.pCurrentPtr[list];
            unsigned room = cur ? ninja_list_room_packets(list, cur) : 0;
            bool direct = room == ~0U;
            ShineWorldStats stats = {0};
            ShinePvrHeader active_hdr = {0};
            for (unsigned i = begin; i < end; ++i) {
                unsigned n = first[i + 1] - first[i];
                if (!(mask[i] & (1U << l))) {
                    continue;
                }
                ShineWorldScene *scene = &shine_cache_bank(s->ids[i])->scene;
                if (!cur || ((uintptr_t)cur & 31U)) {
                    result |= SHNW_FULL;
                    break;
                }
                void *next = shine_world_scene_draw_ex(
                    scene, &work.frame, meshes + first[i], n, l, cur, direct,
                    room, &active_hdr, &stats);
                if (!next || stats.lists_full) {
                    if (next) {
                        cur = next;
                    }
                    result |= SHNW_FULL;
                    break;
                }
                cur = next;
                if (!direct) {
                    room = ninja_list_room_packets(list, cur);
                }
            }
            if (cur) {
                _nj_vertex_buffer_.pCurrentPtr[list] = cur;
            }
            if (stats.headers_emitted || stats.corners_emitted) {
                ninja_stream_epoch[list]++;
                if (direct) {
                    shine_hw_mark_opaque_written();
                }
            }
            if (!direct && cur) {
                shine_hw_list_commit(list, (uint32_t *)cur);
            }
            shine_count_world(&stats);
            if (result & SHNW_FULL) {
                shine_hw_reject_scene();
                ninja_list_limit_fault();
                break;
            }
        }
        if (result & SHNW_FULL || neon < 0) {
            break;
        }
        shz_xmtrx_load_4x4(&camera);
        _nj_sq_base_ = ~0U;
        timing_end(parent);
        draw_stage3_group4(neon);
        /* Publish the signs' last model before static cells read the
         * cursors and rebind the store queues. */
        ninja_flush_stream();
        parent = timing_begin(TIMING_WORLD);
        shz_xmtrx_load_4x4(&scaled);
        begin = end;
    } while (next_cell < s->cell_count);
    _nj_control_3d_flag_ = saved_ctrl3d;
    shz_xmtrx_load_4x4(&camera);
    _nj_sq_base_ = ~0U;
    if (!(result & SHNW_FULL)) {
        scene_wall_set(&local_wall);
    }
    timing_end(parent);
    return result;
}

unsigned shine_submit(int stage, const ShineSelection *s)
{
    return shine_submit_ex(stage, s, 1);
}
#endif
