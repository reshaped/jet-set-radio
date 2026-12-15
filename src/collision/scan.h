#ifndef JGR_COLLISION_SCAN_H
#define JGR_COLLISION_SCAN_H

#include "collision/query.h"

/* BLOCK_ENTRY reads the entry entry_offset bytes into a full block, the one
 * block_offset bytes into name##_entries. TAIL_ENTRY reads one from the
 * block after the full ones */
#define BLOCK_ENTRY(name, block_offset, entry_offset)                          \
    ((CollisionEntry *)((char *)*(CollisionEntry **)((char *)name##_entries +  \
                                                     (block_offset)) +         \
                        (entry_offset)))
#define TAIL_ENTRY(name, entry_offset)                                         \
    ((CollisionEntry *)((char *)name##_entries[name##_block] + (entry_offset)))

/* SCAN_POOL visits each entry of name's pool in the order queued. it calls
 * visit with name, the entry, its block and its index. the caller must
 * declare the unsigned i, j, offset and block_offset it steps. SCAN_QUERIES
 * scans the segment, sphere and capsule pools in turn. it declares its own
 * offset and block_offset for the last two scans */
#define SCAN_POOL(name, visit)                                                 \
    i = 0;                                                                     \
    block_offset = i * sizeof(CollisionEntry *);                               \
    while (i < name##_block) {                                                 \
        j = 0;                                                                 \
        offset = ENTRY_OFFSET(j);                                              \
        do {                                                                   \
            visit(name, BLOCK_ENTRY(name, block_offset, offset), i, j);        \
            ++j;                                                               \
            offset += sizeof(CollisionEntry);                                  \
        } while (j < POOL_ENTRIES);                                            \
        block_offset += sizeof(CollisionEntry *);                              \
        ++i;                                                                   \
    }                                                                          \
    {                                                                          \
        unsigned tail;                                                         \
        j = 0;                                                                 \
        tail = ENTRY_OFFSET(j);                                                \
        while (j < name##_count) {                                             \
            visit(name, TAIL_ENTRY(name, tail), name##_block, j);              \
            tail += sizeof(CollisionEntry);                                    \
            ++j;                                                               \
        }                                                                      \
    }

#define SCAN_QUERIES(visit)                                                    \
    SCAN_POOL(segment, visit)                                                  \
    {                                                                          \
        unsigned offset, block_offset;                                         \
        SCAN_POOL(sphere, visit)                                               \
    }                                                                          \
    {                                                                          \
        unsigned offset, block_offset;                                         \
        SCAN_POOL(capsule, visit)                                              \
    }

extern int collision_dynamic;
/* these test each queued query with one target: a tree's or a group's entry, or
 * the grid. they skip a target while task_used is set for its task */
void check_nodes(CollisionEntry *target);
void check_group(CollisionEntry *target);
void check_special(void);
/* free the last check's hits. it then tests each queued query with each queued
 * tree and group, and with the grid. it tests each pair of bodies once. it adds
 * each hit to its side's list, but never clears a list: each registration
 * clears its own. a head no registration cleared points at freed hits. the hits
 * last until the next check */
void check_collisions(void);

#endif
