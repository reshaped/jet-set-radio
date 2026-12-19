/* On frame 4008 in Shibuya the skater can miss a landing when the heap
 * fragments. Retain collision blocks between ticks. If the pool needs
 * another block, release the scenery cache and retry. Report allocation
 * failure before the game loses a hit. */
#include <assert.h>
#include <math.h>
#include <setjmp.h>
#include <stdlib.h>
#include "collision/bodies.h"
#include "collision/contact.h"
#include "collision/query.h"
#include "collision/registration.h"
#include "crash.h"
#include "shine_stage.h"

TaskUsed task_used[TASK_COUNT];

static void *live_ptrs[512];
static unsigned live_count;
static unsigned malloc_calls, free_calls, unloads;
static unsigned fake_total = 1836000, fake_largest = 1836000;
static unsigned shine_cache_bytes;
static int can_unload = 1;

static jmp_buf crash_jmp;
static unsigned crashed_kind, crashed_bytes, crashed_total, crashed_largest;

void *syMalloc(unsigned bytes)
{
    ++malloc_calls;
    if (bytes > fake_largest || bytes > fake_total) {
        return NULL;
    }
    assert(live_count < sizeof(live_ptrs) / sizeof(live_ptrs[0]));
    void *p = malloc(bytes);
    assert(p);
    live_ptrs[live_count++] = p;
    fake_total -= bytes;
    if (fake_largest > fake_total) {
        fake_largest = fake_total;
    }
    return p;
}

void syFree(void *ptr)
{
    if (!ptr) {
        return;
    }
    ++free_calls;
    for (unsigned i = 0; i < live_count; ++i) {
        if (live_ptrs[i] == ptr) {
            live_ptrs[i] = live_ptrs[--live_count];
            free(ptr);
            return;
        }
    }
    assert(0 && "syFree of unknown pointer");
}

void syMallocStat(unsigned *total, unsigned *largest)
{
    *total = fake_total;
    *largest = fake_largest;
}

void shine_stage_unload(void)
{
    ++unloads;
    if (can_unload && shine_cache_bytes) {
        fake_total += shine_cache_bytes;
        if (shine_cache_bytes > fake_largest) {
            fake_largest = shine_cache_bytes;
        }
        shine_cache_bytes = 0;
    }
}

_Noreturn void crash_collision_heap(unsigned kind, unsigned bytes,
                                    unsigned total, unsigned largest)
{
    crashed_kind = kind;
    crashed_bytes = bytes;
    crashed_total = total;
    crashed_largest = largest;
    longjmp(crash_jmp, 1);
}

/* Geometry math stubs for segment_triangle landing raycast */
float vector_dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

float vector_distance(Vec3 *a, Vec3 *b)
{
    float dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

float njUnitVector(Vec3 *v)
{
    float len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0.0F) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
    return len;
}

float njOuterProduct(Vec3 *a, Vec3 *b, Vec3 *out)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
    return sqrtf(out->x * out->x + out->y * out->y + out->z * out->z);
}

float njDistanceP2PL(Vec3 *point, Plane *plane, Vec3 *projection)
{
    Vec3 diff = {point->x - plane->point.x, point->y - plane->point.y,
                 point->z - plane->point.z};
    float d = vector_dot(&diff, &plane->normal);
    if (projection) {
        projection->x = point->x - d * plane->normal.x;
        projection->y = point->y - d * plane->normal.y;
        projection->z = point->z - d * plane->normal.z;
    }
    return fabsf(d);
}

float njDistanceL2PL(Line *line, Plane *plane, Vec3 *intersection)
{
    float denom = vector_dot(&line->direction, &plane->normal);
    if (fabsf(denom) < 1e-6F) {
        return 1.0F;
    }
    Vec3 diff = {plane->point.x - line->origin.x,
                 plane->point.y - line->origin.y,
                 plane->point.z - line->origin.z};
    float t = vector_dot(&diff, &plane->normal) / denom;
    intersection->x = line->origin.x + t * line->direction.x;
    intersection->y = line->origin.y + t * line->direction.y;
    intersection->z = line->origin.z + t * line->direction.z;
    return 0.0F;
}

int point_in_triangle(Vec3 **tri, Vec3 *point, Plane *plane)
{
    (void)plane;
    CHECK_TRIANGLE(point, tri, yes);
    return 0;
yes:
    return 1;
}

void triangle_displacement(Vec3 *out, Vec3 **tri, Vec3 **previous, Vec3 *point)
{
    (void)tri;
    (void)previous;
    (void)point;
    *out = (Vec3){0, 0, 0};
}

int triangle_rotation(Vec3 **tri, Vec3 **previous)
{
    (void)tri;
    (void)previous;
    return 0;
}

void segment_nodes(CollisionNode *n)
{
    (void)n;
}
void segment_group(CollisionGroup *g)
{
    (void)g;
}
void segment_special(void *d)
{
    (void)d;
}
void sphere_nodes(CollisionNode *n)
{
    (void)n;
}
void sphere_group(CollisionGroup *g)
{
    (void)g;
}
void sphere_special(void *d)
{
    (void)d;
}
void capsule_nodes(CollisionNode *n)
{
    (void)n;
}
void capsule_group(CollisionGroup *g)
{
    (void)g;
}
void capsule_special(void *d)
{
    (void)d;
}

int main(void)
{
    /* Boot-time collision initialization before Shine scenery cache loads. */
    init_collisions();
    unsigned boot_allocs = live_count;
    assert(boot_allocs > 0);
    assert(segment_hits_entries[0] != NULL && segment_hits_entries[5] != NULL);

    Segment *skater_ray = create_segment(1);
    assert(skater_ray);

    /* After the scenery cache takes 1,458 KiB, 40,736 bytes remain free. The
     * largest gap holds 2,976 bytes. One SegmentHit block needs 4,400. */
    shine_cache_bytes = 729U * 2048U;
    fake_total = 40736U;
    fake_largest = 2976U;

    unsigned mallocs_before = malloc_calls;
    unsigned frees_before = free_calls;

    /* Elevated Shibuya landing surface at Y = 12.0 and street at Y = 0.0. */
    Vec3 land_v0 = {-20.0F, 12.0F, -20.0F};
    Vec3 land_v1 = {20.0F, 12.0F, -20.0F};
    Vec3 land_v2 = {0.0F, 12.0F, 20.0F};
    Vec3 *land_tri[3] = {&land_v0, &land_v1, &land_v2};
    Plane land_plane = {{0.0F, 12.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};

    Vec3 street_v0 = {-50.0F, 0.0F, -50.0F};
    Vec3 street_v1 = {50.0F, 0.0F, -50.0F};
    Vec3 street_v2 = {0.0F, 0.0F, 50.0F};
    Vec3 *street_tri[3] = {&street_v0, &street_v1, &street_v2};
    Plane street_plane = {{0.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}};

    float skater_y = 25.0F;
    float skater_vy = 0.0F;
    for (unsigned frame = 1; frame <= 4008; ++frame) {
        clear_collisions();
        clear_hits();
        clear_segment_hits();
        clear_sphere_hits();
        clear_capsule_hits();
        clear_pair_hits();

        /* Trigger scripted jump right before frame 4008 so landing occurs at
         * 4008. */
        if (frame == 3990) {
            skater_y = 28.2F;
            skater_vy = 0.0F;
        }
        float prev_y = skater_y;
        skater_vy -= 0.1F;
        skater_y += skater_vy;

        Hit *player_hits = NULL;
        Vec3 ray_start = {0.0F, prev_y + 1.0F, 0.0F};
        Vec3 ray_end = {0.0F, skater_y - 0.5F, 0.0F};
        register_segment(skater_ray, &ray_start, &ray_end, &player_hits, 1, 1);

        query_id = 1;
        query_hits = &player_hits;
        query_segment = skater_ray;
        segment_origin = &skater_ray->start;
        segment_start = &skater_ray->start;
        segment_end = &skater_ray->end;
        segment_direction = &skater_ray->direction;
        segment_bounds = &skater_ray->bounds;
        query_tag = skater_ray->tag;
        collision_id = 0;
        collision_tag = 7;
        collision_hits = NULL;

        segment_triangle(&land_plane, land_tri, NULL, STRIP_WINDING);
        segment_triangle(&street_plane, street_tri, NULL, STRIP_WINDING);

        if (player_hits) {
            const SegmentHit *sh = player_hits->data;
            skater_y = sh->point.y;
            skater_vy = 0.0F;
        }
        assert(skater_y >= 12.0F);
    }

    /* All 4,008 ticks reuse the same blocks. The skater lands at Y = 12. */
    assert(malloc_calls == mallocs_before && free_calls == frees_before);
    assert(unloads == 0);
    assert(fabsf(skater_y - 12.0F) < 1e-4F);

    /* The 301st hit needs a seventh block. Releasing the scenery cache must
     * make room for it. */
    clear_hits();
    clear_segment_hits();
    Hit *surge_hits = NULL;
    query_hits = &surge_hits;
    for (unsigned i = 0; i < 6 * POOL_ENTRIES + 1; ++i) {
        segment_triangle(&land_plane, land_tri, NULL, STRIP_WINDING);
    }
    assert(unloads == 1 && shine_cache_bytes == 0);
    unsigned recorded = 0;
    for (Hit *h = surge_hits; h; h = h->next) {
        ++recorded;
    }
    assert(recorded == 6 * POOL_ENTRIES + 1);

    /* DMA still owns the scenery cache. The eighth block must fail with a
     * collision heap error. */
    shine_cache_bytes = 729U * 2048U;
    fake_total = 40736U;
    fake_largest = 2976U;
    can_unload = 0;
    if (!setjmp(crash_jmp)) {
        /* The next allocation crosses into the eighth block. */
        for (unsigned i = 0; i < 50; ++i) {
            (void)alloc_segment_hits();
        }
        assert(0 && "expected crash_collision_heap");
    }
    assert(crashed_kind == COLLISION_KIND_segment_hits);
    assert(crashed_bytes == sizeof(SegmentHit) * POOL_ENTRIES);
    assert(crashed_total == 40736U && crashed_largest == 2976U);

    /* Clean shutdown frees all retained collision blocks. */
    free_segment(skater_ray);
    release_collisions();
    assert(live_count == 0);
    return 0;
}
