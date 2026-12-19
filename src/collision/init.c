#include "collision/query.h"
#if defined(DREAMCAST) && defined(NONMATCHING)
#include "collision/bodies.h"
#include "collision/contact.h"

/* Allocate the first blocks before the scenery cache claims the heap. Reuse
 * them across ticks. */
enum {
    PREALLOC_QUERY_BLOCKS = 3,
    PREALLOC_HITS_BLOCKS = 10,
    PREALLOC_SEGMENT_HIT_BLOCKS = 6,
    PREALLOC_SPHERE_HIT_BLOCKS = 4,
    PREALLOC_CAPSULE_HIT_BLOCKS = 4,
    PREALLOC_PAIR_HIT_BLOCKS = 3
};

static int collisions_initialized;

#define PREALLOC_POOL(name, type, count)                                       \
    do {                                                                       \
        unsigned b;                                                            \
        for (b = 0; b < (count); ++b) {                                        \
            if (!name##_entries[b]) {                                          \
                name##_entries[b] = allocate_collision_bytes(                  \
                    sizeof(type) * POOL_ENTRIES, COLLISION_KIND_##name);       \
            }                                                                  \
        }                                                                      \
    } while (0)

#define RELEASE_POOL(name)                                                     \
    do {                                                                       \
        unsigned b;                                                            \
        for (b = 0; b < POOL_BLOCKS; ++b) {                                    \
            if (name##_entries[b]) {                                           \
                syFree(name##_entries[b]);                                     \
                name##_entries[b] = 0;                                         \
            }                                                                  \
        }                                                                      \
        name##_block = 0;                                                      \
        name##_count = 0;                                                      \
    } while (0)

void release_collisions(void)
{
    RELEASE_POOL(segment);
    RELEASE_POOL(sphere);
    RELEASE_POOL(capsule);
    RELEASE_POOL(nodes);
    RELEASE_POOL(group);
    RELEASE_POOL(pair);
    RELEASE_POOL(hits);
    RELEASE_POOL(segment_hits);
    RELEASE_POOL(sphere_hits);
    RELEASE_POOL(capsule_hits);
    RELEASE_POOL(pair_hits);
    clear_special();
    collisions_initialized = 0;
}
#endif

void init_collisions(void)
{
    unsigned i;

#if defined(DREAMCAST) && defined(NONMATCHING)
    if (!collisions_initialized) {
        for (i = 0; i < POOL_BLOCKS; ++i) {
            segment_entries[i] = 0;
            sphere_entries[i] = 0;
            capsule_entries[i] = 0;
            nodes_entries[i] = 0;
            group_entries[i] = 0;
            pair_entries[i] = 0;
            hits_entries[i] = 0;
            segment_hits_entries[i] = 0;
            sphere_hits_entries[i] = 0;
            capsule_hits_entries[i] = 0;
            pair_hits_entries[i] = 0;
        }
        collisions_initialized = 1;
    }
    segment_block = segment_count = 0;
    sphere_block = sphere_count = 0;
    capsule_block = capsule_count = 0;
    nodes_block = nodes_count = 0;
    group_block = group_count = 0;
    pair_block = pair_count = 0;
    hits_block = hits_count = 0;
    segment_hits_block = segment_hits_count = 0;
    sphere_hits_block = sphere_hits_count = 0;
    capsule_hits_block = capsule_hits_count = 0;
    pair_hits_block = pair_hits_count = 0;

    PREALLOC_POOL(segment, CollisionEntry, PREALLOC_QUERY_BLOCKS);
    PREALLOC_POOL(sphere, CollisionEntry, PREALLOC_QUERY_BLOCKS);
    PREALLOC_POOL(capsule, CollisionEntry, PREALLOC_QUERY_BLOCKS);
    PREALLOC_POOL(group, CollisionEntry, PREALLOC_QUERY_BLOCKS);
    PREALLOC_POOL(pair, CollisionEntry, PREALLOC_QUERY_BLOCKS);
    PREALLOC_POOL(hits, Hit, PREALLOC_HITS_BLOCKS);
    PREALLOC_POOL(segment_hits, SegmentHit, PREALLOC_SEGMENT_HIT_BLOCKS);
    PREALLOC_POOL(sphere_hits, SphereHit, PREALLOC_SPHERE_HIT_BLOCKS);
    PREALLOC_POOL(capsule_hits, CapsuleHit, PREALLOC_CAPSULE_HIT_BLOCKS);
    PREALLOC_POOL(pair_hits, PairHit, PREALLOC_PAIR_HIT_BLOCKS);
#else
    i = 0;
    do {
        segment_entries[i] = 0;
        sphere_entries[i] = 0;
        capsule_entries[i] = 0;
        nodes_entries[i] = 0;
        group_entries[i] = 0;
        pair_entries[i] = 0;
        ++i;
    } while (i < POOL_BLOCKS);
    segment_block = 0;
    segment_count = 0;
    sphere_block = 0;
    sphere_count = 0;
    capsule_block = 0;
    capsule_count = 0;
    nodes_block = 0;
    nodes_count = 0;
    group_block = 0;
    group_count = 0;
    pair_block = 0;
    pair_count = 0;

    for (i = 0; i < POOL_BLOCKS; ++i) {
        hits_entries[i] = 0;
    }
    hits_block = 0;
    hits_count = 0;

    i = 0;
    do {
        segment_hits_entries[i] = 0;
        sphere_hits_entries[i] = 0;
        capsule_hits_entries[i] = 0;
        pair_hits_entries[i] = 0;
        ++i;
    } while (i < POOL_BLOCKS);
    segment_hits_block = 0;
    segment_hits_count = 0;
    sphere_hits_block = 0;
    sphere_hits_count = 0;
    capsule_hits_block = 0;
    capsule_hits_count = 0;
    pair_hits_block = 0;
    pair_hits_count = 0;
#endif
}

void clear_collisions(void)
{
    clear_segment();
    clear_sphere();
    clear_capsule();
    clear_nodes();
    clear_group();
    clear_pair();
    clear_special();
}
