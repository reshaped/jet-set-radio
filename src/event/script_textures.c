#include "event/script_model.h"

void rotate_script_textures(TextureList *list, int steps)
{
    int i;
    unsigned j;

#ifdef NONMATCHING
    if (!list || !list->textures || list->count == 0) {
        return;
    }
#endif
    for (i = 0; i < steps; ++i) {
        TextureName first = list->textures[0];
#ifdef __MWERKS__
        unsigned offset;
        unsigned long previous;
#endif

        for (j = 1; j < list->count; ++j) {
            list->textures[j - 1] = list->textures[j];
        }

#ifdef __MWERKS__
        /* the original stores to textures[j - 1] as textures[-1] plus j
         * names of 12 bytes */
        offset = ((j << 1) + (unsigned)j) << 2;
        previous = (unsigned long)list->textures + (-(int)sizeof(TextureName));
        *(TextureName *)(previous + offset) = first;
#else
        list->textures[j - 1] = first;
#endif
    }
}
