#include "enemy/final/stagelast_set00.h"

/* the names from offset bytes past list->textures + start */
#define NAMES(offset, start)                                                   \
    ((TextureName *)((char *)(list->textures + (start)) + (offset)))

#pragma opt_common_subs off
#pragma opt_propagation off
void cycle_set00_textures(Set00Task *actor, TextureList *list, int count)
{
    TextureName first = list->textures[0];
#ifdef __MWERKS__
    /* this arm builds the original's code. each name takes the next one's
     * place. a pass moves two names while three or more remain, and the last
     * one or two move singly */
    int i, bound, last, delta, offset, tail;

    delta = -1;
    i = 0;
    if (count + delta > 0) {
        last = count - 1;
        bound = count - 3;
        if (last > 2) {
            offset = i;
            do {
                NAMES(offset, 0)[0] = NAMES(offset, 1)[0];
                NAMES(offset, 0)[1] = NAMES(offset, 1)[1];
                offset += 2 * sizeof(TextureName);
                i += 2;
            } while (i < bound);
        }
        goto start_tail;
    next:
        NAMES(tail, 0)[0] = NAMES(tail, 1)[0];
        tail += sizeof(TextureName);
        ++i;
    test:
        if (i < count) {
            goto next;
        }
    }
    *MOTION_KEY(TextureName, list->textures, i, sizeof(unsigned)) = first;
    return;

start_tail:
    tail = ((i << 1) + (unsigned)i) << 2;
    delta = -1;
    count += delta;
    goto test;
#else
    int i;
    for (i = 0; i + 1 < count; ++i) {
        list->textures[i] = list->textures[i + 1];
    }
    list->textures[i] = first;
#endif
}
