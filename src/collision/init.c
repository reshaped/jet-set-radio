#include "collision/query.h"

void init_collisions(void)
{
    unsigned i;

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
