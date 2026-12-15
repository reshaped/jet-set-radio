/* the effect textures are read as an EFTX file whose pointers are offsets from
 * the file's start. relocate_effect_textures makes each an address, in place.
 * a second call would add the file's address again */
#include "player/player_assets.h"
#ifdef NONMATCHING
#include <stdint.h>
_Static_assert(
    sizeof(void *) == 4,
    "EFTX in-place pointer relocation requires a 32-bit pointer ABI");
#endif

/* make the offset in ptr the address it stands for */
#define RELOCATE(ptr) ((ptr) = (void *)((unsigned)(ptr) + (unsigned)file))

/* the loops below are spelled as the original's code runs them, and these
 * passes could reshape them */
#pragma opt_loop_invariants off
#pragma opt_common_subs off
#pragma opt_strength_reduction off
#pragma opt_propagation off
#pragma opt_unroll_loops off
/* the file's resources end at the first whose list is null. its lists table
 * holds file->count entries, of which a null one stays null */
TextureResource *relocate_effect_textures(void)
{
    unsigned two, minus_two, zero;
    TextureResource *resource;
    TextureList **lists;
    void **images;
    unsigned count, i, pair_limit;
    EffectTextureFile *file = EFFECT_TEXTURES;
    unsigned minus_one;
    unsigned offset, tail_offset, j;
    TextureList *list;
    if (file->magic != EFTX) {
        for (;;) {
        }
    }

    /* the loops' constants live in variables, which opt_propagation off keeps
     * CodeWarrior from replacing by their values. so the pair loop tests count
     * + 1 + -1 > 2, as the original's code does */
    minus_one = -1;
    minus_two = -2;
    two = 2;
    zero = 0;
    RELOCATE(EFFECT_TEXTURES->resources);
    RELOCATE(EFFECT_TEXTURES->lists);
    resource = EFFECT_TEXTURES->resources;
    lists = EFFECT_TEXTURES->lists;
    while ((list = resource->list)) {
        /* the offset is already in list, which RELOCATE would load again */
        resource->list = (TextureList *)((unsigned)list + (unsigned)file);
        RELOCATE(resource->images);
        list = resource->list;
        RELOCATE(list->textures);
        count = list->count;
        images = resource->images;
        i = zero;
        /* relocate two image pointers a pass while more than two remain, then
         * the rest one at a time. the goto puts the remainder loop's setup
         * after the return, where the original's code has it */
        if (i < count) {
            unsigned count_plus_one = count + 1;
            pair_limit = count + minus_two;
            if (count_plus_one + minus_one > two) {
                offset = zero;
                do {
                    RELOCATE(*(void **)((char *)images + offset));
                    RELOCATE(((void **)((char *)images + offset))[1]);
                    i += 2;
                    offset += 2 * sizeof(void *);
                } while (i < pair_limit);
            }
            goto remainder;
            do {
                RELOCATE(*(void **)((char *)images + tail_offset));
                ++i;
                tail_offset += sizeof(void *);
            test_tail:;
            } while (i < count);
        }
        ++resource;
    }

    j = 0;
    offset = j;
    for (; j < file->count; offset += sizeof(TextureList *), ++j) {
        TextureList *value = *(TextureList **)((char *)lists + offset);
        if (value) {
            *(TextureList **)((char *)lists + offset) =
                (TextureList *)((unsigned)value + (unsigned)EFFECT_TEXTURES);
        }
    }
    return EFFECT_TEXTURES->resources;
remainder:
    tail_offset = i * sizeof(void *);
    goto test_tail;
}
