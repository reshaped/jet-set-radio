/* Feed real visibility sets, placement rows and SHNW banks through the
 * shipping selection, residency and packet code. Only GDFS, the allocator,
 * overlay draws and live VRAM are substituted on the host. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "archives/gdrom.h"
#include "stages/draw.h"
#include "stages/kogane/cells.h"
#include "shine_cache.h"
#include "task/attract_readiness.h"
#include "task/pool.h"

unsigned char stage_buffer[0x2e0000] __attribute__((aligned(32)));
static CellVisibility visibility[114];
static int visible_cells[114][128];
CellVisibility *stage_visibility = visibility;
Placement *stage1_group3_cells[63];
ScaledPlacement *stage2_group2_cells[114];
Stage3Placement *stage3_group2_cells[46];
TaskPlacement *stage5_group2_cells[71];
Vec3 stage_camera_position, stage_camera_direction;
Vec3 view_origin, view_edge_a, view_edge_b;
float stage_detail_scale = 1;
float stage_distance_limit, stage_range_x, stage_range_z;
float range_a_limit = 1e8F, range_a_x, range_a_z;
float range_c_limit = 1e8F, range_c_x, range_c_z;
float stage5_lod_distance_0 = 250, stage5_lod_distance_1 = 250,
      stage5_lod_distance_2 = 250;
float stage5_draw_distance_0 = 4000, stage5_draw_distance_1 = 4000,
      stage5_draw_distance_2 = 4000;
float stage6_lod_distance_0 = 400, stage6_lod_distance_2 = 250;
float stage6_draw_distance_0 = 3000, stage6_draw_distance_2 = 2000;

static int stage, modifiers;
static unsigned ready_areas = ~0U;
int shibuya_cell_area(int c)
{
    static const int areas[] = {
#include "content/stage1_attract_data.inc"
    };
    return areas[c];
}
int kogane_cell_area(int c)
{
    return c;
}
int benten_cell_area(int c)
{
    return c;
}
int stage1_area_status(int a)
{
    return ready_areas & (1U << a) ? 2 : 0;
}
int stage2_area_status(int a)
{
    (void)a;
    return 2;
}
int stage3_area_status(int a)
{
    (void)a;
    return 2;
}
void njControl3D(unsigned f)
{
    (void)f;
}
void draw_stage1_group5(int c)
{
    (void)c;
    ++modifiers;
}
void draw_stage2_group4(int c)
{
    (void)c;
    ++modifiers;
}
void draw_stage3_group4(int c)
{
    (void)c;
}
void draw_stage5_group3(int c)
{
    (void)c;
    ++modifiers;
}

/* Like the game, secure a contiguous loader buffer before the cache
 * asks for heap stats. Each split costs one extra Shinobi header. */
enum { AREA_COST = AREA_BUFFER_BYTES + 32, TASK_COST = TASK_HEAP_RESERVE + 32 };
static unsigned capacity = 1430000, largest_block = 1430000, allocated;
int reserve_area_buffer(void)
{
    return capacity >= AREA_COST && largest_block >= AREA_COST;
}
void syMallocStat(unsigned *total, unsigned *largest)
{
    unsigned used = AREA_COST + (allocated ? allocated + 32 : 0);
    *total = capacity - used;
    *largest = largest_block < capacity ? largest_block : capacity;
    *largest = *largest > used ? *largest - used : 0;
}
void *syMalloc(unsigned bytes)
{
    assert(!allocated && bytes + AREA_COST + TASK_COST <= largest_block &&
           bytes + AREA_COST + TASK_COST <= capacity);
    allocated = bytes;
    return aligned_alloc(32, bytes);
}
void syFree(void *p)
{
    free(p);
    allocated = 0;
}

static FILE *disc;
static int busy, pending, reads, truncated, corrupt, read_bytes, stop_timeout,
    short_read, warming, wait_timeout;
static void *dma;
int gdFsStopRd(GdFile *f)
{
    (void)f;
    if (stop_timeout) {
        return -1;
    }
    pending = 0;
    return 0;
}
int gdFsGetNumRd(GdFile *f)
{
    (void)f;
    return read_bytes - short_read;
}
GdFile *gdFsOpen(const char *name, GdDirectory *dir)
{
    assert(!strcmp(name, "STAGECHK.AFS") && !dir);
    return (GdFile *)disc;
}
void gdFsClose(GdFile *f)
{
    (void)f;
    pending = 0;
}
int gdFsGetFileSize(GdFile *f, int *bytes)
{
    assert(fseek((FILE *)f, 0, SEEK_END) == 0);
    *bytes = truncated ? 2048 : ftell((FILE *)f);
    return 1;
}
int gdFsSeek(GdFile *f, int sector, int origin)
{
    assert(!pending && origin == 0);
    return fseek((FILE *)f, sector * 2048, SEEK_SET);
}
int gdFsTell(GdFile *f)
{
    return ftell((FILE *)f) / 2048;
}
int gdFsReqRd32(GdFile *f, int count, void *dest)
{
    assert(!pending && !((uintptr_t)dest & 31) && count > 0 &&
           (warming || count <= 32));
    if (busy) {
        busy = 0;
        return 0;
    }
    ++reads;
    pending = 3;
    int result = fread(dest, 2048, count, (FILE *)f);
    dma = dest;
    read_bytes = result * 2048;
    if (corrupt) {
        ((unsigned char *)dest)[sizeof(ShineWorldHeader) + 1] ^= 1;
    }
    return result;
}
int gdFsGetStat(GdFile *f)
{
    (void)f;
    if (!pending) {
        return GD_REQUEST_COMPLETE;
    }
    --pending;
    return pending == 2 ? GD_REQUEST_BUSY
           : pending    ? GD_REQUEST_READ
                        : GD_REQUEST_COMPLETE;
}

int gdFsWaitCompleteReq(GdFile *f)
{
    assert(warming && pending);
    if (wait_timeout) {
        return -1;
    }
    while (gdFsGetStat(f) != GD_REQUEST_COMPLETE) {
    }
    return 0;
}

static unsigned verify_stream(const uint8_t *buf, const uint8_t *end,
                              ShineWorldList list)
{
    assert(((uintptr_t)(end - buf) & 31U) == 0U);
    const uint32_t *p = (const uint32_t *)buf;
    const uint32_t *e = (const uint32_t *)end;
    unsigned headers = 0;
    unsigned strips = 0;
    unsigned verts = 0;
    bool in_strip = false;
    unsigned strip_verts = 0;
    const uint32_t expect_list = (list == SHINE_WLIST_OPAQUE)  ? 0x00000000U
                                 : (list == SHINE_WLIST_PUNCH) ? 0x04000000U
                                                               : 0x02000000U;

    while (p < e) {
        uint32_t w0 = p[0];
        uint32_t kind = w0 & 0xe0000000U;
        if (kind == 0x80000000U) {
            /* Polygon header */
            assert(!in_strip);
            assert((w0 & 0x07000000U) == expect_list);
            headers++;
        } else if (kind == 0xe0000000U) {
            /* Vertex */
            float sx, sy, inv_w;
            memcpy(&sx, &p[1], 4);
            memcpy(&sy, &p[2], 4);
            memcpy(&inv_w, &p[3], 4);
            assert(isfinite(sx) && isfinite(sy) && isfinite(inv_w));
            assert(inv_w > 0.0F && inv_w <= 2.0F);
            verts++;
            strip_verts++;
            if ((w0 & 0xf0000000U) == 0xf0000000U) {
                assert(strip_verts >= 3U);
                strips++;
                strip_verts = 0;
                in_strip = false;
            } else {
                in_strip = true;
            }
        } else {
            fprintf(stderr, "Unexpected PVR word0=0x%08x\n", w0);
            abort();
        }
        p += 8;
    }
    assert(!in_strip);
    assert(headers <= strips);
    return verts;
}
static shz_mat4x4_t matrix;
static ShineWorldView view = {
    .cx = 320, .cy = 240, .width = 640, .height = 480, .near_z = 1};
static unsigned submitted, unshadowed, shadowed_punch;
static void verify_shadows(const ShineWorldScene *scene)
{
    for (unsigned i = 0; i < scene->cell_count; ++i) {
        const ShineWorldCell *mesh = scene->cells + i;
        unsigned tag = mesh->reserved;
        const Placement *p =
            (const void *)(stage_buffer + (tag & SHINE_PLACEMENT_MASK));
        int receive = !(stage == 1 && (tag & SHINE_GROUP_MASK) == 3 &&
                        p->index >= 46 && p->index <= 52);
        for (unsigned l = 0; l < SHINE_WORLD_LISTS; ++l) {
            for (unsigned j = 0; j < mesh->count[l]; ++j) {
                unsigned id = scene->refs[mesh->first[l] + j];
                const ShineWorldBlock *b = scene->blocks + id;
                const ShineWorldMaterialDesc *m =
                    scene->material_descs + b->material;
                assert(!!(b->flags & SHINE_WFLAG_RECEIVE_SHADOW) == receive);
                assert(!!(m->flags & SHINE_WFLAG_RECEIVE_SHADOW) == receive);
                assert(!!(m->pcw & 0x80) == receive);
                if (l == SHINE_WLIST_PUNCH) {
                    unshadowed += !receive;
                    shadowed_punch += receive;
                }
            }
        }
    }
}
static unsigned expected[SHINE_MAX_BANKS], counts[3], expected_count, frame;
static unsigned char packets[1024 * 1024] __attribute__((aligned(32)));

unsigned shine_submit(int district, const ShineSelection *s)
{
    assert(district == stage && s->count == expected_count);
    for (unsigned i = 0; i < s->count; ++i) {
        unsigned id = s->ids[i];
        assert(expected[id]);
        ShineResident *r = shine_cache_bank(id);
        assert(r->scene.blob);
        verify_shadows(&r->scene);
        if (!frame && !i) {
            /* A view centered on this set exercises each district's mesh
             * selector and packet writer without a replay. */
            ShineWorldPos v = r->centers[0];
            float m[16] = {1, 0, 0, 0, 0,    1,    0,         0,
                           0, 0, 1, 0, -v.x, -v.y, 200 - v.z, 1};
            memcpy(&matrix, m, sizeof m);
            stage_camera_position = (Vec3){v.x, v.y, v.z - 200};
            stage_camera_direction = (Vec3){0, 1, 0};
            stage_distance_limit = 1e8F;
            stage_range_x = range_a_x = range_c_x = v.x;
            stage_range_z = range_a_z = range_c_z = v.z;
            view.scale_x = view.scale_y = 320;
        }
        uint16_t ids[SHINE_MAX_MESHES];
        ShineSphereView spheres = shine_sphere_view(
            &matrix, view.scale_x, view.scale_y, 320, 240, view.near_z);
        shz_xmtrx_load_4x4(&matrix);
        unsigned n = shine_select_meshes(stage, s->owner[i], r, &spheres, ids);
        shine_world_scene_begin(&r->scene);
        for (unsigned l = 0; l < 3; ++l) {
            ShineWorldStats st = {0};
            uint8_t *end = shine_world_scene_draw(&r->scene, &matrix, &view,
                                                  ids, n, l, packets, false,
                                                  sizeof packets / 32, &st);
            assert(!st.lists_full);
            assert(verify_stream(packets, end, l) == st.corners_emitted);
            submitted += st.corners_emitted;
            counts[l] += (end - packets) / 32;
        }
    }
    return SHNW_DRAWN;
}

static void camera(void)
{
    float m[16];
    assert(scanf("%f%f", &view.scale_x, &view.scale_y) == 2);
    for (unsigned i = 0; i < 16; ++i) {
        assert(scanf("%f", m + i) == 1);
    }
    memcpy(&matrix, m, sizeof m);
    Vec3 eye;
    assert(scanf("%f%f%f", &eye.x, &eye.y, &eye.z) == 3);
    stage_camera_position = eye;
    float x = m[2], y = m[6], z = m[10];
    stage_camera_direction = (Vec3){x, y, z};
    view_origin = (Vec3){eye.x - 350 * x, eye.y - 350 * y, eye.z - 350 * z};
    float a = cosf(37.5F * 0.01745329252F), b = sinf(37.5F * 0.01745329252F);
    view_edge_a = (Vec3){x * a + z * b, y, z * a - x * b};
    view_edge_b = (Vec3){x * a - z * b, y, z * a + x * b};
    float scale = 800 / hypotf(x, z);
    stage_range_x = eye.x + scale * x;
    stage_range_z = eye.z + scale * z;
    stage_distance_limit = 1200 * 1200;
}

static void revisit(const ShineDistrict *d)
{
    ShineSelection a = {0}, b = {0};
    unsigned sectors = 0;
    for (unsigned id = 0; id < d->bank_count; ++id) {
        unsigned size = d->banks[id].sectors;
        if (size > d->sectors) {
            continue;
        }
        if (sectors + size > d->sectors) {
            b.ids[b.count++] = id;
            sectors += size;
            break;
        }
        a.ids[a.count++] = id;
        sectors += size;
    }
    assert(a.count && b.count && sectors > d->sectors);
    unsigned status;
    do {
        status = shine_cache_request(d, &a);
    } while (status == SHNW_PENDING);
    assert(!status && allocated >= sectors * 2048);
    assert(shine_cache_request(d, &b) == SHNW_PENDING && pending);
    assert(shine_cache_request(d, &a) == 0 && pending);
    do {
        status = shine_cache_request(d, &b);
    } while (status == SHNW_PENDING);
    assert(!status);
    int before = reads;
    assert(shine_cache_request(d, &a) == 0 && reads == before);
    shine_stage_unload();
}

static void load_view(const ShineDistrict *d, ShineSelection *s)
{
    unsigned status;
    do {
        status = shine_cache_request(d, s);
    } while (status == SHNW_PENDING);
    assert(!status);
}

static void reuse_hole(const ShineDistrict *d)
{
    /* Fill an arena with 2+1, then replace 2 by 0 without relocating 1. */
    unsigned old = d->banks[2].sectors + d->banks[1].sectors;
    assert(d->banks[0].sectors <= d->banks[2].sectors);
    capacity = largest_block = old * 2048 + AREA_COST + TASK_COST;
    ShineSelection a = {.count = 1, .ids = {2}};
    ShineSelection ab = {.count = 2, .ids = {1, 2}};
    ShineSelection bc = {.count = 2, .ids = {0, 1}};
    /* The first view fits alone, but the district peak would starve the next
     * task. Reject the load before reading. */
    capacity -= 32;
    int before = reads;
    assert(shine_cache_request(d, &ab) == SHNW_HEAP);
    assert(!allocated && !pending && reads == before);
    capacity += 32;
    load_view(d, &a);
    assert(allocated == old * 2048);
    load_view(d, &ab);
    const void *b = shine_cache_bank(1)->scene.blob;
    load_view(d, &bc);
    assert(b && shine_cache_bank(1)->scene.blob == b);
    assert(shine_cache_bank(0)->sector == 0);
    ShineSelection oversized = {.count = 3, .ids = {0, 1, 2}};
    assert(shine_cache_request(d, &oversized) == SHNW_HEAP);
    assert(shine_cache_ready(d, &bc));
    shine_stage_unload();
    capacity = largest_block = 1430000;
}

static void test_preload(const ShineDistrict *d, const uint8_t *priority)
{
    unsigned active = 0, all = 0;
    for (unsigned i = 0; i < d->bank_count; ++i) {
        all += d->banks[i].sectors;
        if (priority[i] && priority[i] != SHINE_PRELOAD_ALTERNATE) {
            active += d->banks[i].sectors;
        }
    }
    assert(all >= active && active >= d->sectors);
    warming = 1;
    capacity = largest_block = 2048 * active + AREA_COST + 224 * 1024 + 32;
    assert(!shine_cache_preload_district(d, priority));
    assert(allocated == 2048 * active);
    for (unsigned i = 0; i < d->bank_count; ++i) {
        assert(!!shine_cache_bank(i)->scene.blob ==
               (priority[i] && priority[i] != SHINE_PRELOAD_ALTERNATE));
    }
    shine_stage_unload();
    capacity = largest_block = 2048 * all + AREA_COST + 224 * 1024 + 32;
    assert(!shine_cache_preload_district(d, priority));
    for (unsigned i = 0; i < d->bank_count; ++i) {
        assert(!!shine_cache_bank(i)->scene.blob == !!priority[i]);
    }
    int before = reads;
    assert(!shine_cache_preload_district(d, priority) && reads == before);
    shine_stage_unload();
    capacity = largest_block = 2048 * d->sectors + AREA_COST + 352 * 1024 + 32;
    assert(!shine_cache_preload_district(d, priority));
    for (unsigned i = 0; i < d->bank_count; ++i) {
        if (priority[i] == SHINE_PRELOAD_VIEW) {
            assert(shine_cache_bank(i)->scene.blob);
        }
    }
    shine_stage_unload();
    busy = 1;
    before = reads;
    assert(!shine_cache_preload_district(d, priority));
    assert(!pending && allocated && reads == before && !busy);
    shine_stage_unload();
    short_read = 1;
    assert(shine_cache_preload_district(d, priority) == SHNW_DISC);
    assert(!pending && !allocated);
    short_read = 0;
    wait_timeout = stop_timeout = 1;
    assert(shine_cache_preload_district(d, priority) == SHNW_DISC);
    assert(pending && allocated);
    wait_timeout = stop_timeout = 0;
    shine_cache_service_retiring();
    assert(!pending && !allocated);
    corrupt = 1;
    assert(shine_cache_preload_district(d, priority) == SHNW_FORMAT);
    assert(!pending && allocated);
    corrupt = 0;
    shine_stage_unload();
    warming = 0;
    capacity = largest_block = 1430000;
}

static void test_placement_ranges(void)
{
    uint32_t pair = (1U << SHINE_NEAR_SHIFT) | (1U << SHINE_FAR_SHIFT) | 15U;
    uint32_t far_only = (2U << SHINE_FAR_SHIFT) | 8U;
    ShineWorldCell cells[] = {
        {.reserved = pair, .variant = 200},
        {.reserved = pair, .variant = 199},
        {.reserved = far_only, .variant = 65},
        {.reserved = far_only, .variant = 13},
    };
    assert(shine_mesh_ranges_valid(cells, 4));
    assert(!shine_mesh_ranges_valid(cells, 3));
    cells[1].reserved = far_only;
    assert(!shine_mesh_ranges_valid(cells, 4));
    cells[1].reserved = pair;
    cells[2].variant = 64;
    assert(!shine_mesh_ranges_valid(cells, 4));
    cells[2].variant = 65;
    cells[0].reserved = cells[1].reserved = pair | 0x2e0000U;
    assert(!shine_mesh_ranges_valid(cells, 4));
    cells[0].reserved = cells[1].reserved = 0;
    assert(!shine_mesh_ranges_valid(cells, 4));
}

int main(int argc, char **argv)
{
    test_placement_ranges();
    assert(argc == 4);
    disc = fopen(argv[1], "rb");
    assert(disc);
    stage = atoi(argv[2]);
    FILE *archive = fopen(argv[3], "rb");
    uint32_t toc[4];
    assert(archive && fread(toc, 4, 4, archive) == 4 &&
           toc[3] <= sizeof stage_buffer);
    assert(!fseek(archive, toc[2], SEEK_SET));
    assert(fread(stage_buffer, 1, toc[3], archive) == toc[3]);
    fclose(archive);
    const ShineDistrict *d = &shine_districts[stage];
    if (stage == 1) {
        reuse_hole(d);
    }
    int root, alt, tested = 0;
    while (scanf("%d%d%u", &root, &alt, &frame) == 3) {
        int *visible = visible_cells[root], n;
        assert(scanf("%d", &n) == 1 && n < 128);
        for (int i = 0; i < n; ++i) {
            assert(scanf("%d", visible + i) == 1);
        }
        visible[n] = -1;
        visibility[root].visible = visible;
        memset(expected, 0, sizeof expected);
        expected_count = 0;
        for (int i = -1; i < n; ++i) {
            unsigned c = i < 0 ? root : visible[i];
            for (unsigned j = 0; j < d->splits; ++j) {
                const ShineVariant *v = &d->variants[j];
                if (v->cell != c) {
                    continue;
                }
                void *p = alt ? stage_buffer + v->offset : NULL;
                if (stage == 1) {
                    stage1_group3_cells[c] = p;
                }
                if (stage == 2) {
                    stage2_group2_cells[c] = p;
                }
                if (stage == 3) {
                    stage3_group2_cells[c] = p;
                }
                if (stage == 5) {
                    stage5_group2_cells[c] = p;
                }
                if (stage == 5 && c == 41 && alt) {
                    assert(*(int *)((unsigned char *)p + 2 * 52) == 30);
                }
                if (alt) {
                    c = d->cells + j;
                }
                break;
            }
            for (unsigned j = d->offsets[c]; j < d->offsets[c + 1]; ++j) {
                expected_count += !expected[d->ids[j]]++;
            }
        }
        uint8_t priority[SHINE_MAX_BANKS] = {0};
        shine_preload_order(stage, d, root, priority);
        for (unsigned i = 0; i < d->bank_count; ++i) {
            assert((priority[i] == SHINE_PRELOAD_VIEW) == !!expected[i]);
        }
        if (frame) {
            camera();
        }
        if (!tested && expected_count) {
            test_preload(d, priority);
            shine_stage_begin_picture();
            capacity = 256 * 1024;
            assert(!shine_stage_draw(stage, &root, 1));
            assert(shine_stage_path() == SHNW_HEAP && !allocated);
            capacity = 1430000;
            largest_block = 1024;
            shine_stage_begin_picture();
            assert(!shine_stage_draw(stage, &root, 1));
            assert(shine_stage_path() == SHNW_HEAP && !allocated);
            largest_block = capacity;
            truncated = 1;
            shine_stage_begin_picture();
            assert(!shine_stage_draw(stage, &root, 1));
            assert(shine_stage_path() == SHNW_DISC && !allocated);
            truncated = 0;
            shine_stage_begin_picture();
            assert(!shine_stage_draw(stage, &root, 1) && pending);
            stop_timeout = 1;
            shine_stage_unload();
            assert(allocated && pending);
            assert(!shine_stage_draw(stage, &root, 1));
            assert(allocated && pending);
            memset(dma, 0, 32); /* Late completion still owns this memory. */
            stop_timeout = 0;
            shine_stage_unload();
            assert(!allocated && !pending);
            short_read = 1;
            for (unsigned i = 0; i < 5; ++i) {
                shine_stage_begin_picture();
                assert(!shine_stage_draw(stage, &root, 1));
                if (shine_stage_path() != SHNW_PENDING) {
                    break;
                }
            }
            assert(shine_stage_path() == SHNW_DISC && !allocated);
            short_read = 0;
            corrupt = 1;
            for (unsigned i = 0;; ++i) {
                assert(i < 500);
                shine_stage_begin_picture();
                assert(!shine_stage_draw(stage, &root, 1));
                if (shine_stage_path() != SHNW_PENDING) {
                    break;
                }
            }
            assert(shine_stage_path() == SHNW_FORMAT && allocated && !pending);
            corrupt = 0;
            int attempts = reads;
            shine_stage_begin_picture();
            assert(!shine_stage_draw(stage, &root, 1));
            assert(shine_stage_path() == SHNW_FORMAT && reads == attempts);
            shine_stage_unload();
            if (stage == 1) {
                /* Even with other free fragments, leave a contiguous
                 * task reserve in the largest span. */
                largest_block = d->sectors * 2048 + AREA_COST + TASK_COST;
                shine_stage_begin_picture();
                assert(!shine_stage_draw(stage, &root, 1) && pending);
                assert(allocated == d->sectors * 2048);
                shine_stage_unload();
                largest_block = capacity;
                shine_stage_begin_picture();
                assert(!shine_stage_draw(stage, NULL, 0));
                assert(shine_stage_path() == SHNW_LIMIT && !allocated);
            }
            busy = 1;
            tested = 1;
        }
        memset(counts, 0, sizeof counts);
        modifiers = 0;
        for (unsigned i = 0;; ++i) {
            assert(i < 500);
            shine_stage_begin_picture();
            if (shine_stage_draw(stage, &root, 1)) {
                break;
            }
            assert(shine_stage_path() == SHNW_PENDING && !modifiers);
        }
        assert(!expected_count || shine_stage_path() == SHNW_DRAWN);
        if (!SHINE_BAKED_SHADOWS && (stage == 1 || stage == 2 || stage == 5)) {
            assert(modifiers == n + 1);
        }
        if (stage == 1 && root == 23 && !frame) {
            int roots[] = {1, 2, 23, root};
            int before = reads;
            unsigned saved = allocated;
            assert(saved > d->sectors * 2048);
            shine_stage_begin_picture();
            assert(!shine_stage_draw(1, roots, 4));
            assert(shine_stage_path() == SHNW_EXIT && reads == before &&
                   allocated == saved && !pending);
            /* With only the current area and passage ready, the extra
             * roots contribute no geometry. The warm view still draws. */
            ready_areas = (1U << 2) | (1U << 5);
            shine_stage_begin_picture();
            assert(shine_stage_draw(1, roots, 4));
            assert(shine_stage_path() == SHNW_DRAWN && reads == before);
            ready_areas = ~0U;
        }
        if (frame) {
            assert(counts[0]);
            printf("%u,%u,%u,%u,%u\n", frame, counts[0], counts[1], counts[2],
                   counts[0] + counts[1] + counts[2]);
        }
    }
    fprintf(stderr, "Stage %d, %u KiB cache, %d reads\n", stage,
            allocated / 1024, reads);
    assert(tested && reads && submitted);
    assert(stage != 1 || unshadowed);
    assert(stage != 3 || shadowed_punch);
    shine_stage_unload();
    if (stage == 1 || stage == 2) {
        revisit(d);
    }
    assert(!pending && !allocated);
    fclose(disc);
    return 0;
}
