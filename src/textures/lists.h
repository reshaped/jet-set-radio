#ifndef JGR_TEXTURE_LISTS_H
#define JGR_TEXTURE_LISTS_H

#include "archives/buffers.h"
#include "textures/texture.h"

/* id is a list of count names. the initializer after the macro fills its
 * images. both arrays are static, so BIND_LIST(id), id's binding, works only
 * in the file that defines id */
#define DEFINE_LIST(id, count) DEFINE_PARTIAL_LIST(id, count, count)

/* id has room for capacity names and images, but counts only the first
 * count. process_transition binds and loads no others */
#define DEFINE_PARTIAL_LIST(id, capacity, count)                               \
    static TextureName id##_names[capacity] = {{0}};                           \
    TextureList id = {id##_names, count};                                      \
    static void *id##_images[capacity]
#define BIND_LIST(id) {&id, id##_images}

#endif
