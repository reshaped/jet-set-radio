#ifndef JGR_COLLISION_POOL_H
#define JGR_COLLISION_POOL_H

#include "task/pool.h"
#include "task/task.h"
#include "motion/vec3.h"

enum { POOL_BLOCKS = 50, POOL_ENTRIES = 50 };

/* Hit.type */
enum HitType { HIT_SEGMENT, HIT_SPHERE, HIT_CAPSULE, HIT_PAIR = 4 };

/* an entry of a hit list. a list runs in order of distance, and hits of one
 * distance in the order added. type says what data points to: a SegmentHit,
 * SphereHit, CapsuleHit or PairHit. tag is the other side's tag: a query's, a
 * face's or a body's. id is the other side's task ID */
typedef struct Hit Hit;
struct Hit {
    unsigned short tag, type;
    int id;
    float distance;
    void *data;
    Hit *next;
};

/* a queued registration. shape is the query, tree, group or body. hits is
 * the list its hits go to, or null, and id is its task's ID. a check skips
 * an entry while task_used[id] is set, so id must be below TASK_COUNT */
typedef struct {
    void *shape;
    Hit **hits;
    int id;
} CollisionEntry;

typedef struct SegmentHit SegmentHit;
typedef struct SphereHit SphereHit;
typedef struct CapsuleHit CapsuleHit;
typedef struct PairHit PairHit;

/* a pool of up to POOL_BLOCKS blocks of POOL_ENTRIES entries, each block
 * allocated on first use. name##_block counts the full blocks, and name##_count
 * the entries in the block after them. alloc_##name returns the next entry, and
 * clear_##name frees every block */
#define DECLARE_COLLISION_POOL(name, type)                                     \
    void clear_##name(void);                                                   \
    type *alloc_##name(void);                                                  \
    extern unsigned name##_block, name##_count;                                \
    extern type *name##_entries[POOL_BLOCKS]

/* segment, sphere and capsule hold the queued queries, group the groups and
 * pair the bodies. hits holds the hits, and the _hits pools their data */
DECLARE_COLLISION_POOL(segment, CollisionEntry);
DECLARE_COLLISION_POOL(sphere, CollisionEntry);
DECLARE_COLLISION_POOL(capsule, CollisionEntry);

/* the static trees' pool, which has no alloc_nodes. nothing queues a tree, so
 * check_collisions finds the pool empty */
void clear_nodes(void);
extern unsigned nodes_block;
extern unsigned nodes_count;
extern CollisionEntry *nodes_entries[POOL_BLOCKS];

DECLARE_COLLISION_POOL(group, CollisionEntry);
DECLARE_COLLISION_POOL(pair, CollisionEntry);
DECLARE_COLLISION_POOL(hits, Hit);
DECLARE_COLLISION_POOL(segment_hits, SegmentHit);
DECLARE_COLLISION_POOL(sphere_hits, SphereHit);
DECLARE_COLLISION_POOL(capsule_hits, CapsuleHit);
DECLARE_COLLISION_POOL(pair_hits, PairHit);
#undef DECLARE_COLLISION_POOL

/* test target with each body queued after it. target lies at index in the pair
 * pool's block */
void check_pair(CollisionEntry *target, unsigned block, unsigned index);

#if defined(DREAMCAST) && defined(NONMATCHING)
extern void syMallocStat(unsigned *total, unsigned *largest);
_Noreturn void crash_collision_heap(unsigned kind, unsigned bytes,
                                    unsigned total, unsigned largest);
#if SHINE_SCENERY
void shine_stage_unload(void);
#endif

enum {
    COLLISION_KIND_segment = 1,
    COLLISION_KIND_sphere = 2,
    COLLISION_KIND_capsule = 3,
    COLLISION_KIND_group = 4,
    COLLISION_KIND_pair = 5,
    COLLISION_KIND_hits = 6,
    COLLISION_KIND_segment_hits = 7,
    COLLISION_KIND_sphere_hits = 8,
    COLLISION_KIND_capsule_hits = 9,
    COLLISION_KIND_pair_hits = 10,
    COLLISION_KIND_query = 11,
    COLLISION_KIND_group_model = 12,
    COLLISION_KIND_body_model = 13,
    COLLISION_KIND_follow = 14,
    COLLISION_KIND_LIMIT = 0x100
};

static inline void *allocate_collision_bytes(unsigned bytes, unsigned kind)
{
    void *ptr = syMalloc(bytes);
#if SHINE_SCENERY
    if (!ptr) {
        /* Collision queries, hit lists and models take priority over the
         * reloadable world geometry cache. */
        shine_stage_unload();
        ptr = syMalloc(bytes);
    }
#endif
    if (!ptr) {
        unsigned total, largest;
        syMallocStat(&total, &largest);
        crash_collision_heap(kind, bytes, total, largest);
    }
    return ptr;
}

static inline _Noreturn void fail_collision_limit(unsigned kind, unsigned bytes)
{
    unsigned total, largest;
    syMallocStat(&total, &largest);
    crash_collision_heap(COLLISION_KIND_LIMIT | kind, bytes, total, largest);
}

/* Retain allocated pool blocks across ticks instead of freeing and
 * fragmenting the heap every frame. Unload scenery cache on surge growth
 * and fail loudly rather than silently dropping collision intersections. */
#define COLLISION_POOL(name, type, at)                                         \
    unsigned name##_count, name##_block;                                       \
    type *name##_entries[POOL_BLOCKS];                                         \
    void clear_##name(void)                                                    \
    {                                                                          \
        name##_block = 0;                                                      \
        name##_count = 0;                                                      \
    }                                                                          \
    type *alloc_##name(void)                                                   \
    {                                                                          \
        unsigned index;                                                        \
        type *result;                                                          \
        if (name##_block == POOL_BLOCKS - 1 &&                                 \
            name##_count == POOL_ENTRIES - 1) {                                \
            fail_collision_limit(COLLISION_KIND_##name,                        \
                                 sizeof(type) * POOL_ENTRIES);                 \
        }                                                                      \
        if (!name##_entries[name##_block]) {                                   \
            name##_entries[name##_block] = allocate_collision_bytes(           \
                sizeof(type) * POOL_ENTRIES, COLLISION_KIND_##name);           \
        }                                                                      \
        index = name##_count;                                                  \
        result = at(type, name##_entries[name##_block], index);                \
        if ((name##_count = index + 1) >= POOL_ENTRIES) {                      \
            ++name##_block;                                                    \
            name##_count = 0;                                                  \
        }                                                                      \
        return result;                                                         \
    }
#else
/* the port's alloc_##name returns null when syMalloc fails. it returns null
 * too where the next entry would be the last block's last. name##_block thus
 * stays below POOL_BLOCKS, as clear_##name and the scans need. the original's
 * alloc_##name loops forever once it takes that entry */
#ifdef NONMATCHING
#define CHECK_COLLISION_SLOT(name)                                             \
    if (!name##_entries[name##_block] ||                                       \
        (name##_block == POOL_BLOCKS - 1 && name##_count == POOL_ENTRIES - 1)) \
        return 0;
#else
#define CHECK_COLLISION_SLOT(name)
#endif

/* define name's pool. at(type, base, i) is entry i of the block at base */
#define COLLISION_POOL(name, type, at)                                         \
    unsigned name##_count, name##_block;                                       \
    type *name##_entries[POOL_BLOCKS];                                         \
    void clear_##name(void)                                                    \
    {                                                                          \
        unsigned i;                                                            \
        for (i = 0; i <= name##_block; ++i) {                                  \
            if (name##_entries[i]) {                                           \
                syFree(name##_entries[i]);                                     \
                name##_entries[i] = 0;                                         \
            }                                                                  \
        }                                                                      \
        name##_block = 0;                                                      \
        name##_count = 0;                                                      \
    }                                                                          \
    type *alloc_##name(void)                                                   \
    {                                                                          \
        unsigned index;                                                        \
        type *result;                                                          \
        if (!name##_entries[name##_block])                                     \
            name##_entries[name##_block] =                                     \
                syMalloc(sizeof(type) * POOL_ENTRIES);                         \
        CHECK_COLLISION_SLOT(name)                                             \
        index = name##_count;                                                  \
        result = at(type, name##_entries[name##_block], index);                \
        if ((name##_count = index + 1) >= POOL_ENTRIES) {                      \
            if (++name##_block >= POOL_BLOCKS)                                 \
                for (;;) {                                                     \
                }                                                              \
            name##_count = 0;                                                  \
        }                                                                      \
        return result;                                                         \
    }
#endif

#define ELEMENT_AT(type, base, i) (&(base)[i])

/* on the SH-4, a CollisionEntry takes 12 bytes and a Hit 20. ENTRY_OFFSET
 * spells 12 * i with a shift and an add. HIT_AT spells base plus 20 * i bytes
 * alike */
#if defined(__SH4__)
#define ENTRY_OFFSET(i) ((((i) << 1) + (unsigned)(i)) * 4)
#define ENTRY_AT(type, base, i) ((type *)((char *)(base) + ENTRY_OFFSET(i)))
#define HIT_AT(type, base, i)                                                  \
    ((type *)((char *)(base) + (((i) << 2) + (unsigned)(i)) * 4))
#else
#define ENTRY_OFFSET(i) ((i) * sizeof(CollisionEntry))
#define ENTRY_AT(type, base, i) (&(base)[i])
#define HIT_AT(type, base, i) (&(base)[i])
#endif

#endif
