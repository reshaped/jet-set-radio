#include "collision/query.h"

unsigned nodes_count, nodes_block;
CollisionEntry *nodes_entries[POOL_BLOCKS];
void clear_nodes(void)
{
#if !(defined(DREAMCAST) && defined(NONMATCHING))
    unsigned i;
    for (i = 0; i <= nodes_block; ++i) {
        if (nodes_entries[i]) {
            syFree(nodes_entries[i]);
            nodes_entries[i] = 0;
        }
    }
#endif
    nodes_block = 0;
    nodes_count = 0;
}
