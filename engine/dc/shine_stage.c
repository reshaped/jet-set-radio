/* Stage bank selection, shadow field lookup, and SHNW/Ninja dispatch. */
#if SHINE_SCENERY && (defined(DREAMCAST) || defined(SHINE_WORLD_TEST))
#include <stddef.h>
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_mem.h>
#include <sh4zam/shz_scalar.h>
#include <sh4zam/shz_xmtrx.h>
#ifdef DREAMCAST
#include <dc/render.h>
#include <dc/timing.h>
#include "midpoint.h"
#endif
#include "archives/buffers.h"
#include "stages/draw.h"
#include "stages/group.h"
#include "stages/stage_time.h"
#include "stages/kogane/cells.h"
#include "stages/benten/district.h"
#include "task/attract_readiness.h"
#include "port.h"
#define SHINE_SHADOW_FIELD_DATA
#include "shine_cache.h"
#include <shine/transfer.h>
#ifdef DREAMCAST
#include "enemy/enemy_group.h"
#include "game.h"
#include "draw/render.h"
#include "crowd.h"
#include "traffic.h"
#endif

#ifdef DREAMCAST
extern NJS_SCREEN _nj_screen_;
extern Float _nj_scr_aspect_x_, _nj_scr_aspect_y_;
extern NJS_MATRIX _nj_view_matrix_;
extern Uint32 _nj_control_3d_flag_;
extern uint32_t ninja_view_epoch;
extern int32_t ninja_unit_depth;
void ninja_set_tm_casters_active(_Bool active);
#endif

void draw_stage2_group4(int cell);
void draw_stage5_group3(int cell);

static unsigned path;
static int shnw_baked_stage;
#ifdef DREAMCAST
static int active_stage_group = -1;
static unsigned hold, midpoint_fallback;
static ShineWorldStats work;
static shz_mat4x4_t shnw_camera;
static shz_mat4x4_t shnw_camera_inv;
static int shnw_camera_rigid;
static uint32_t shnw_camera_epoch;

static inline int shnw_same_view(void)
{
    return ninja_unit_depth == 0 && ninja_view_epoch == shnw_camera_epoch;
}

static int matrix_is_rigid(const shz_mat4x4_t *m)
{
    shz_vec3_t v0 = m->col[0].xyz;
    shz_vec3_t v1 = m->col[1].xyz;
    shz_vec3_t v2 = m->col[2].xyz;
    float c0 = shz_vec3_magnitude_sqr(v0);
    float c1 = shz_vec3_magnitude_sqr(v1);
    float c2 = shz_vec3_magnitude_sqr(v2);
    return shz_fabsf(c0 - 1.0F) < 1e-2F && shz_fabsf(c1 - 1.0F) < 1e-2F &&
           shz_fabsf(c2 - 1.0F) < 1e-2F &&
           shz_fabsf(shz_vec3_dot(v0, v1)) < 1e-2F &&
           shz_fabsf(shz_vec3_dot(v0, v2)) < 1e-2F &&
           shz_fabsf(shz_vec3_dot(v1, v2)) < 1e-2F;
}

int shine_has_neon(unsigned cell)
{
    return stage3_group4_cells[cell] != NULL;
}

void shine_count_world(const ShineWorldStats *stats)
{
    work.blocks_tested += stats->blocks_tested;
    work.blocks_drawn += stats->blocks_drawn;
    work.positions_transformed += stats->positions_transformed;
    work.corners_emitted += stats->corners_emitted;
    work.headers_emitted += stats->headers_emitted;
    work.triangles_clipped += stats->triangles_clipped;
}

void shine_stage_work(unsigned *tested, unsigned *drawn, unsigned *positions,
                      unsigned *packets)
{
    *tested = work.blocks_tested;
    *drawn = work.blocks_drawn;
    *positions = work.positions_transformed;
    *packets = work.headers_emitted + work.corners_emitted;
}
#endif

int shine_active_stage(void)
{
#ifdef DREAMCAST
    return (!queue_paused && !render_enabled()) ? active_stage_group : -1;
#else
    return 0;
#endif
}

void shine_stage_bind(unsigned group)
{
#ifdef DREAMCAST
    shine_cache_forget_bindings();
    active_stage_group = (int)group;
    reset_traffic();
    if (group == 0U) {
        bind_traffic();
    }
    if (group + 1U < 7U && shine_districts[group + 1U].bank_count) {
        const ShineDistrict *district = &shine_districts[group + 1U];
        uint8_t priority[SHINE_MAX_BANKS] = {0};
        shine_preload_order((int)group + 1, district, get_stage_cell(),
                            priority);
        shine_cache_preload_district(district, priority);
    }
#else
    (void)group;
#endif
}

void shine_stage_begin_picture(void)
{
    shine_cache_service_retiring();
#ifdef DREAMCAST
    /* If a read completes between pictures, start the new renderer at
     * the next tick boundary. Keep servicing the drive in both pictures. */
    hold = port_is_midpoint() ? 0 : midpoint_fallback;
    midpoint_fallback = 0;
    work = (ShineWorldStats){0};
#endif
    shnw_baked_stage = 0;
    path = 0;
}

int shine_stage_baked_active(void)
{
#ifdef DREAMCAST
    return shnw_baked_stage != 0 && shnw_same_view();
#else
    return shnw_baked_stage != 0;
#endif
}

__attribute__((noinline)) int shine_stage_point_shadowed(float x, float y,
                                                         float z)
{
#ifdef SHINE_HAVE_SHADOW_FIELDS
    unsigned st = (unsigned)shnw_baked_stage;
    if (!st || st >= 7U) {
        return 0;
    }
    const ShineShadowField *f = &shine_shadow_fields[st];
    if (!f->vol_count) {
        return 0;
    }
    float fx = (x - f->min_x) * f->inv_cell_x;
    float fz = (z - f->min_z) * f->inv_cell_z;
    if (!(fx >= 0.0F && fx < 16.0F && fz >= 0.0F && fz < 16.0F)) {
        return 0;
    }
    unsigned cell = ((unsigned)(int)fz << 4) | (unsigned)(int)fx;
    unsigned beg = f->grid_offsets[cell];
    unsigned end = f->grid_offsets[cell + 1U];
    for (unsigned i = beg; i < end; ++i) {
        const ShineStageShadowVol *v = &f->vols[f->grid_ids[i]];
        if (!(x >= (float)v->low[0] && x <= (float)v->high[0] &&
              y >= (float)v->low[1] && y <= (float)v->high[1] &&
              z >= (float)v->low[2] && z <= (float)v->high[2])) {
            continue;
        }
        if (v->plane_count) {
            const ShineShadowPlane *p = f->planes + v->offset;
            unsigned inside = 1;
            for (unsigned k = 0; k < v->plane_count; ++k) {
                if (shz_fipr((float)p[k].nx, (float)p[k].ny, (float)p[k].nz,
                             p[k].d, x, y, z, 1.0F) > 16.0F) {
                    inside = 0;
                    break;
                }
            }
            if (inside) {
                return 1;
            }
        } else {
            int dx = v->high[0] - v->low[0];
            int dy = v->high[1] - v->low[1];
            int dz = v->high[2] - v->low[2];
            if (dx <= 0 || dy <= 0 || dz <= 0) {
                continue;
            }
            int iy =
                (int)shz_divf_fsrra((y - (float)v->low[1]) * 4.0F, (float)dy);
            int iz =
                (int)shz_divf_fsrra((z - (float)v->low[2]) * 8.0F, (float)dz);
            if (iy < 0) {
                iy = 0;
            } else if (iy > 3) {
                iy = 3;
            }
            if (iz < 0) {
                iz = 0;
            } else if (iz > 7) {
                iz = 7;
            }
            unsigned widx = ((unsigned)v->offset << 3) | ((unsigned)iy << 1) |
                            ((unsigned)iz >> 2);
            uint32_t word = f->voxels[widx];
            if (!word) {
                continue;
            }
            int ix =
                (int)shz_divf_fsrra((x - (float)v->low[0]) * 8.0F, (float)dx);
            if (ix < 0) {
                ix = 0;
            } else if (ix > 7) {
                ix = 7;
            }
            unsigned bidx = (((unsigned)iz & 3U) << 3) | (unsigned)ix;
            if ((word >> bidx) & 1U) {
                return 1;
            }
        }
    }
#else
    (void)x;
    (void)y;
    (void)z;
#endif
    return 0;
}

#ifdef DREAMCAST
__attribute__((noinline)) int toon_shadowed(void)
{
    if (!shnw_baked_stage ||
        !(_nj_control_3d_flag_ &
          (NJD_CONTROL_3D_SHADOW | NJD_CONTROL_3D_TRANS_MODIFIER)) ||
        !shnw_same_view()) {
        return 0;
    }
    shz_vec4_t p = shz_xmtrx_read_col(3);
    shz_vec3_t w;
    if (shnw_camera_rigid) {
        shz_vec3_t d = shz_vec3_sub(p.xyz, shnw_camera.col[3].xyz);
        const shz_vec4_t *c = shnw_camera.col;
        w = shz_vec3_dot3(d, c[0].xyz, c[1].xyz, c[2].xyz);
        w.y += 5.0F;
    } else {
        const shz_vec4_t *c = shnw_camera_inv.col;
        w.x = shz_fipr(c[0].x, c[1].x, c[2].x, c[3].x, p.x, p.y, p.z, 1.0F);
        w.y = shz_fipr(c[0].y, c[1].y, c[2].y, c[3].y + 5.0F, p.x, p.y, p.z,
                       1.0F);
        w.z = shz_fipr(c[0].z, c[1].z, c[2].z, c[3].z, p.x, p.y, p.z, 1.0F);
    }
    return shine_stage_point_shadowed(w.x, w.y, w.z);
}
#endif

unsigned shine_stage_path(void)
{
    return path;
}

/* Select the same texture bank as the original placement draw. A texture
 * slot is local to the near or far model, even when geometry is shared. */
void *shine_texture_list(int stage, unsigned group, unsigned slot)
{
#define BANK(n, g, suffix, flag)                                               \
    case (n << 12) | flag | g: {                                               \
        TextureList **bank = stage##n##_group##g##suffix;                      \
        unsigned count = sizeof(stage##n##_group##g##suffix) / sizeof(*bank);  \
        return slot < count ? bank[slot] : NULL;                               \
    }
#define NEAR_BANK(n, g) BANK(n, g, _textures, 0)
#define LEVELS(n, g) NEAR_BANK(n, g) BANK(n, g, _lod_textures, 256)
    switch ((stage << 12) | group) {
        LEVELS(1, 0)
        LEVELS(1, 2)
        LEVELS(1, 3)
        LEVELS(2, 0)
        NEAR_BANK(2, 1)
        LEVELS(2, 2)
        LEVELS(3, 0)
        NEAR_BANK(3, 1)
        NEAR_BANK(3, 2)
        LEVELS(5, 0)
        LEVELS(5, 1)
        LEVELS(5, 2)
        LEVELS(6, 0)
        NEAR_BANK(6, 1)
        LEVELS(6, 2)
    }
    return NULL;
#undef LEVELS
#undef NEAR_BANK
#undef BANK
}

static int ready(int stage, int cell)
{
    switch (stage) {
    case 1:
        return stage1_area_status(shibuya_cell_area(cell)) == AREA_READY;
    case 2:
        return stage2_area_status(kogane_cell_area(cell)) == AREA_READY;
    case 3:
        return stage3_area_status(benten_cell_area(cell)) == AREA_READY;
    default:
        return 1;
    }
}

/* Compare live row pointers, including the two mission override directories.
 * Collision and rendering observe the same replacement and restoration. */
static unsigned variant(int stage, const ShineDistrict *d, unsigned cell)
{
    for (unsigned i = 0; i < d->splits; ++i) {
        const ShineVariant *v = &d->variants[i];
        if (cell != v->cell) {
            continue;
        }
        const void *row;
        switch (stage) {
        case 1:
            row = stage1_group3_cells[cell];
            break;
        case 2:
            row = stage2_group2_cells[cell];
            break;
        case 3:
            row = stage3_group2_cells[cell];
            break;
        default:
            row = stage5_group2_cells[cell];
            break;
        }
        if (row == stage_buffer + v->offset) {
            return d->cells + i;
        }
    }
    return cell;
}

static int preload_area(int stage, int cell)
{
    switch (stage) {
    case 1:
        return shibuya_cell_area(cell);
    case 2:
        return kogane_cell_area(cell);
    case 3:
        return benten_cell_area(cell);
    default:
        return 0;
    }
}

/* Stage setup has installed the mission's live replacement rows. Warm the
 * opening camera and its area first, even if some textures are still on
 * the way. Draw selection continues to check texture readiness and rows. */
void shine_preload_order(int stage, const ShineDistrict *d, int root,
                         uint8_t priority[SHINE_MAX_BANKS])
{
    uint8_t view[STAGE2_CELL_COUNT] = {0};
    int area = -1;
    /* Benten and Bantam restore their alternate rows from task callbacks.
     * Shibuya and Kogane select once in stage setup. */
    for (unsigned i = 0; i < d->bank_count; ++i) {
        priority[i] = (stage == 3 || stage == 5) ? SHINE_PRELOAD_ALTERNATE : 0;
    }
    if ((unsigned)root < d->cells && stage_visibility) {
        area = preload_area(stage, root);
        view[root] = 1;
        const int *p = stage_visibility[root].visible;
        while (p && *p >= 0) {
            if ((unsigned)*p < d->cells) {
                view[*p] = 1;
            }
            ++p;
        }
    }
    for (unsigned cell = 0; cell < d->cells; ++cell) {
        int region = preload_area(stage, (int)cell);
        unsigned rank = view[cell] ? SHINE_PRELOAD_VIEW
                        : region == area || region == ATTRACT_PASSAGE
                            ? SHINE_PRELOAD_AREA
                        : ready(stage, (int)cell) ? SHINE_PRELOAD_READY
                                                  : SHINE_PRELOAD_DISTANT;
        unsigned row = variant(stage, d, cell);
        for (unsigned k = d->offsets[row]; k < d->offsets[row + 1]; ++k) {
            unsigned id = d->ids[k];
            if (!priority[id] || rank < priority[id]) {
                priority[id] = (uint8_t)rank;
            }
        }
    }
}

/* Return -1 to cull, 0 for the original model or 1 for its LOD. The XZ
 * range circles are independent of the view-space mesh depth tests. */
__attribute__((noinline)) static int level(int stage, int cell, unsigned g,
                                           Placement *p)
{
    Vec3 *v = &p->position;
    float lod;
    if (p->index < 0) {
        return -1;
    }
    switch (stage) {
    case 1:
        if (g == 0 && (!stage_in_range(v->x, v->z) || !stage_in_view(v))) {
            return -1;
        }
        if (g == 3) {
            if (!stage_in_view(v)) {
                return -1;
            }
            float d2 = camera_distance_squared(v);
            if (d2 > 422500.0F) {
                return -1;
            }
            return d2 >= stage_detail_scale * 90000.0F;
        }
        return camera_distance_squared(v) >= stage_detail_scale * 360000.0F;
    case 2:
        if (g == 1) {
            return in_range_c(v->x, v->z) ? 0 : -1;
        }
        if (!stage_in_range(v->x, v->z)) {
            return -1;
        }
        return camera_distance_squared(v) >=
               stage_detail_scale * (g == 0 ? 160000.0F : 90000.0F);
    case 3:
        if (g != 1 && stage3_cell_range[cell] &&
            !stage3_cell_range[cell](v->x, v->z)) {
            return -1;
        }
        return g == 0 &&
               camera_distance_squared(v) >= stage3_cell_lod_distance_sq[cell];
    case 5:
        lod = g == 0   ? stage5_lod_distance_0
              : g == 1 ? stage5_lod_distance_1
                       : stage5_lod_distance_2;
        break;
    case 6:
        if (g == 1) {
            return 0;
        }
        if ((g == 2 || cell != 0) &&
            !(g == 0 && p->index <= 3 ? in_range_c(v->x, v->z)
                                      : stage_in_range(v->x, v->z))) {
            return -1;
        }
        lod = g == 0 ? stage6_lod_distance_0 : stage6_lod_distance_2;
        break;
    default:
        return -1;
    }
    return camera_distance_squared(v) >= lod * lod;
}

/* Only the district, cell and placement group select a depth limit.
 * Preserve the original comparisons (including squared distances). */
static inline void depth_limits(int stage, unsigned cell, float depth[4])
{
    switch (stage) {
    case 1:
        depth[0] = depth[1] = depth[3] = stage_distance_limit;
        depth[2] = 0;
        break;
    case 2:
        depth[0] = stage_distance_limit;
        depth[1] = range_c_limit;
        depth[2] = depth[3] = 0;
        break;
    case 3:
        depth[0] = depth[1] = depth[2] = depth[3] =
            stage3_cell_draw_distance_sq[cell];
        break;
    case 5:
        depth[0] = stage5_draw_distance_0;
        depth[1] = stage5_draw_distance_1;
        depth[2] = depth[3] = stage5_draw_distance_2;
        break;
    case 6:
        depth[0] = stage6_draw_distance_0;
        depth[1] = 0;
        depth[2] = depth[3] = stage6_draw_distance_2;
        break;
    }
}

/* Run the view-space test over just the selected variants. No callbacks
 * or material changes during the projection loop. Compact in place. */
static __attribute__((noinline)) unsigned
filter_meshes(const ShineResident *bank, const ShineSphereView *view,
              uint16_t *ids, unsigned count, const float depth[4])
{
    const ShineWorldCell *cells = bank->scene.cells;
    unsigned visible = 0;
    for (unsigned j = 0; j < count; ++j) {
        unsigned i = ids[j];
        const ShineWorldCell *mesh = cells + i;
        float limit = depth[mesh->reserved & SHINE_GROUP_MASK];
        shz_vec3_t center =
            shz_xmtrx_transform_point3(shine_load3(bank->centers + i));
        if (limit > 0.0F && center.z > limit) {
            continue;
        }
        unsigned radius = mesh->variant >> 1;
        if (radius && !shine_sphere_visible(view, center, (float)radius)) {
            continue;
        }
        ids[visible++] = i;
    }
    return visible;
}

__attribute__((noinline)) unsigned
shine_select_meshes(int stage, unsigned cell, const ShineResident *bank,
                    const ShineSphereView *view, uint16_t *ids)
{
    unsigned count = 0;
    const ShineWorldCell *cells = bank->scene.cells;
    unsigned cell_count = bank->scene.cell_count;
    /* Evaluate the live placement once. The compiler retained Ninja's
     * order inside both ranges, so skip the other LOD without reading it. */
    for (unsigned first = 0; first < cell_count;) {
        unsigned tag = cells[first].reserved;
        unsigned near_count = tag >> SHINE_NEAR_SHIFT;
        unsigned far_count = (tag >> SHINE_FAR_SHIFT) & SHINE_SPAN_MASK;
        unsigned i = first;
        first += near_count + far_count;
        if (first < cell_count) {
            const ShineWorldCell *ahead = &cells[first];
            SHZ_PREFETCH(ahead);
            SHZ_PREFETCH(stage_buffer +
                         (ahead->reserved & SHINE_PLACEMENT_MASK));
        }
        Placement *p = (void *)(stage_buffer + (tag & SHINE_PLACEMENT_MASK));
        int selected = level(stage, cell, tag & SHINE_GROUP_MASK, p);
        if (selected < 0) {
            continue;
        }
        unsigned end = i + near_count;
        if (selected) {
            i = end;
            end = first;
        }
        for (; i < end; ++i) {
            ids[count++] = i;
        }
    }
    if (!count) {
        return 0;
    }
    float depth[4];
    depth_limits(stage, cell, depth);
    return filter_meshes(bank, view, ids, count, depth);
}

static int draw_world(int stage, const int *roots, unsigned count)
{
    if ((unsigned)stage >= 7 || !shine_districts[stage].bank_count) {
        path |= SHNW_MISSING;
        return 0;
    }
#ifdef DREAMCAST
    if (shine_active_stage() != stage - 1) {
        path |= SHNW_MISSING;
        return 0;
    }
#endif
    const ShineDistrict *d = &shine_districts[stage];
    uint8_t cells[STAGE2_CELL_COUNT];
    uint32_t seen[STAGE2_CELL_COUNT] = {0};
    unsigned n = 0;
    unsigned max_cells =
        d->cells < STAGE2_CELL_COUNT ? d->cells : STAGE2_CELL_COUNT;
    /* Count then consume visits. The last occurrence determines the
     * coplanar priority of each cell, as in scenery_draw_cells. */
    if (!roots) {
        for (unsigned c = 0; c < max_cells; ++c) {
            if (ready(stage, (int)c) && n < STAGE2_CELL_COUNT) {
                cells[n++] = (uint8_t)c;
            }
        }
    } else {
        for (unsigned emit = 0; emit < 2; ++emit) {
            for (unsigned i = 0; i < count; ++i) {
                unsigned root = (unsigned)roots[i];
                if (root >= max_cells) {
                    continue;
                }
                const int *p = stage_visibility[root].visible;
                int c = (int)root;
                do {
                    if ((unsigned)c < max_cells) {
                        if (!emit) {
                            ++seen[c];
                        } else if (!--seen[c] && ready(stage, c) &&
                                   n < STAGE2_CELL_COUNT) {
                            cells[n++] = (uint8_t)c;
                        }
                    }
                } while (p && (c = *p++) >= 0);
            }
        }
    }
    if (!n) {
        return 1;
    }
    ShineSelection s = {.cells = cells, .cell_count = n};
    uint8_t used[SHINE_MAX_BANKS] = {0};
    for (unsigned i = 0; i < n; ++i) {
        unsigned c = variant(stage, d, cells[i]);
        for (unsigned k = d->offsets[c]; k < d->offsets[c + 1]; ++k) {
            unsigned id = d->ids[k];
            if (!used[id]) {
                used[id] = 1;
                s.ids[s.count] = id;
                s.owner[s.count++] = cells[i];
            }
        }
    }
    unsigned status = 0;
    if (s.count) {
        /* Shibuya extra roots last one tick; require full residency to avoid
         * evicting. */
        if (stage == 1 && roots && count > 1) {
            if (!shine_cache_ready(d, &s)) {
                path |= SHNW_EXIT;
                return 0;
            }
        } else {
#ifdef DREAMCAST
            TimingPhase parent = timing_begin(TIMING_RESIDENCY);
#endif
            status = shine_cache_request(d, &s);
#ifdef DREAMCAST
            timing_end(parent);
#endif
        }
#ifdef DREAMCAST
        if (!status && hold) {
            path |= hold;
            return 0;
        }
#endif
        if (!status) {
#ifdef DREAMCAST
            int city_cast = (stage == 1 || stage == 2 || stage == 5);
            int cover_tm = (!SHINE_BAKED_SHADOWS && city_cast) ||
                           enemy_bank_refs[ENEMY_TANK] ||
                           enemy_bank_refs[ENEMY_HELICOPTER] ||
                           enemy_bank_refs[ENEMY_HEAVY_HELICOPTER];
            ninja_set_tm_casters_active(cover_tm != 0);
            status = shine_submit_ex(stage, &s, cover_tm);
#else
            status = shine_submit(stage, &s);
#endif
        }
    }
    path |= status;
    /* A rejected picture still belongs to the submitting renderer. */
    if (status & SHNW_FULL) {
        return 1;
    }
    if (status && !(status & SHNW_DRAWN)) {
        return 0;
    }

    /* Keep animated neon live. Retail modifier volumes also shade moving
     * receivers. */
    if (stage == 3) {
        if (s.count) {
            return 1; /* Interleaved by shine_submit. */
        }
        njControl3D(NJD_CONTROL_3D_SHADOW);
        for (unsigned i = 0; i < n; ++i) {
            draw_stage3_group4(cells[i]);
        }
    } else if (stage == 6) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
    } else {
        njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
        if (SHINE_BAKED_SHADOWS && (status & SHNW_DRAWN)) {
            shnw_baked_stage = stage;
#ifdef DREAMCAST
            shz_memcpy4(&shnw_camera, _nj_view_matrix_, sizeof shnw_camera);
            shnw_camera_epoch = ninja_view_epoch;
            shnw_camera_rigid = matrix_is_rigid(&shnw_camera);
            if (!shnw_camera_rigid) {
                if (shz_mat4x4_determinant(&shnw_camera) != 0.0F) {
                    shz_mat4x4_inverse(&shnw_camera, &shnw_camera_inv);
                } else {
                    shnw_baked_stage = 0;
                }
            }
#endif
            return 1;
        }
        if (SHINE_BAKED_SHADOWS) {
            return 1;
        }
        for (unsigned i = 0; i < n; ++i) {
            if (stage == 1) {
                draw_stage1_group5(cells[i]);
            }
            if (stage == 2) {
                draw_stage2_group4(cells[i]);
            }
            if (stage == 5) {
                draw_stage5_group3(cells[i]);
            }
        }
    }
    return 1;
}

int shine_stage_draw(int stage, const int *roots, unsigned count)
{
#ifdef DREAMCAST
    TimingPhase parent = timing_begin(TIMING_VISIBILITY);
#endif
    int drawn = draw_world(stage, roots, count);
#ifdef DREAMCAST
    if (!drawn && port_is_midpoint()) {
        midpoint_fallback = path & ~(SHNW_DRAWN | SHNW_FULL);
    }
    timing_end(parent);
#endif
    return drawn;
}
#endif
