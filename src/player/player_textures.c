/* a PTEX file stores every pointer as an offset from the file's start */
#include "player/player_assets.h"

#define FIX(ptr) ((ptr) = (void *)((AssetAddress)(ptr) + (AssetAddress)file))

#pragma opt_loop_invariants off
#pragma opt_common_subs off
#pragma opt_strength_reduction off
#pragma opt_propagation off
#pragma opt_unroll_loops off
TextureResource *relocate_player_textures(PlayerTextureFile *file)
{
#ifdef NONMATCHING
    TextureResource *resource;
    PlayerTextures *player;
    unsigned i, set;
    if (!file || file->magic != PTEX || !file->resources || !file->players) {
        return 0;
    }
    FIX(file->resources);
    FIX(file->players);
    for (resource = file->resources; resource->list; ++resource) {
        FIX(resource->list);
        if (resource->list->count &&
            (!resource->images || !resource->list->textures)) {
            file->magic = 0;
            return 0;
        }
        FIX(resource->images);
        FIX(resource->list->textures);
        for (i = 0; i < resource->list->count; ++i) {
            FIX(resource->images[i]);
        }
    }
    for (player = file->players; player->id >= 0; ++player) {
        for (set = 0; set < PLAYER_ASSET_SETS; ++set) {
            for (i = 0; i < PLAYER_SET_SIZE; ++i) {
                if (player->textures[set][i]) {
                    FIX(player->textures[set][i]);
                } else if (set != PLAYER_ASSET_SETS - 1) {
                    file->magic = 0;
                    return 0;
                }
            }
        }
    }
    return file->resources;
#else
    unsigned width, decrement, zero;
    TextureResource *resource;
    PlayerTextures *player;
    void **images;
    unsigned count, i, limit, minus_one;
    unsigned offset, tail, j;
    TextureList *list;
    if (file->magic != PTEX) {
        for (;;) {
        }
    }

    minus_one = -1;
    decrement = -2;
    width = 2;
    zero = 0;
    FIX(file->resources);
    FIX(file->players);
    resource = file->resources;
    player = file->players;
    while ((list = resource->list)) {
        resource->list = (TextureList *)((unsigned)list + (unsigned)file);
        FIX(resource->images);
        list = resource->list;
        FIX(list->textures);
        count = list->count;
        images = resource->images;
        /* this is the port's loop over the list's images. this arm takes
         * them two at a time while more than two remain, then one at a
         * time */
        i = zero;
        if (i < count) {
            unsigned test = count + 1;
            limit = count + decrement;
            if (test + minus_one > width) {
                offset = zero;
                do {
                    FIX(*(void **)((char *)images + offset));
                    FIX(((void **)((char *)images + offset))[1]);
                    i += 2;
                    offset += 2 * sizeof(void *);
                } while (i < limit);
            }
            goto remainder;
            do {
                FIX(*(void **)((char *)images + tail));
                ++i;
                tail += sizeof(void *);
            test_tail:;
            } while (i < count);
        }
        ++resource;
    }

#define TEXTURE_SET(n, required)                                               \
    j = 0;                                                                     \
    offset = 0;                                                                \
    do {                                                                       \
        TextureList *value =                                                   \
            *(TextureList **)((char *)player->textures[n] + offset);           \
        if (value)                                                             \
            *(TextureList **)((char *)player->textures[n] + offset) =          \
                (TextureList *)((unsigned)value + (unsigned)file);             \
        else if (required)                                                     \
            for (;;) {                                                         \
            }                                                                  \
        ++j;                                                                   \
        offset += sizeof(TextureList *);                                       \
    } while (j < PLAYER_SET_SIZE)

    for (; player->id >= 0; ++player) {
        TEXTURE_SET(0, 1);
        TEXTURE_SET(2, 1);
        TEXTURE_SET(1, 1);
        TEXTURE_SET(3, 1);
        TEXTURE_SET(4, 1);
        TEXTURE_SET(5, 0);
    }
    return file->resources;
remainder:
    tail = i * sizeof(void *);
    goto test_tail;
#endif
}
