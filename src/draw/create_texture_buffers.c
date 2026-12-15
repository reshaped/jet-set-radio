#include "draw/texture_buffer.h"
#include "task/pool.h"

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_strength_reduction off
#pragma opt_unroll_loops off

/* -1, loaded through R3 by asm, where CodeWarrior can't see the value. so the
 * clearing loop tests size + 1 + -1 > 2, as the original's code does. a plain
 * -1 would let CodeWarrior fold it into size > 2 */
static inline int minus_one(void)
{
    register int value;
    /* clang-format off */
    asm {
        MOV -1, R3
        MOV R3, value
    }
    /* clang-format on */
    return value;
}
/* the bytes of n texture names, three words each, as a shift and an add */
#define NAME_BYTES(n) ((((n) << 1) + (unsigned)(n)) * sizeof(int))
#else
#define NAME_BYTES(n) ((n) * sizeof(TextureName))
#define minus_one() (-1)
#endif

TextureList *create_texture_buffers(TextureBuffer *buffers, unsigned count)
{
#ifdef NONMATCHING
    TextureList *list;
    TextureName *names;
    unsigned i;

    if (count > 0 && count > 0x7fffffffU / sizeof(TextureName)) {
        return 0;
    }
    list = syMalloc(sizeof(TextureList));
    if (!list) {
        return 0;
    }
    names = count ? syMalloc(count * sizeof(TextureName)) : 0;
    if (count && !names) {
        syFree(list);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        int width = buffers[i].width;
        int height = buffers[i].height;
        unsigned global_index = buffers[i].global_index;
        unsigned short *pixels = buffers[i].pixels;
        TextureInfo *info;
        int size;
        int j;
        if (width <= 0 || height <= 0 || !pixels ||
            (unsigned)width > 0x7fffffffU / (unsigned)height) {
            unsigned k;
            for (k = 0; k < i; ++k) {
                syFree(names[k].filename);
            }
            syFree(names);
            syFree(list);
            return 0;
        }
        info = syMalloc(sizeof(TextureInfo));
        if (!info) {
            unsigned k;
            for (k = 0; k < i; ++k) {
                syFree(names[k].filename);
            }
            syFree(names);
            syFree(list);
            return 0;
        }
        size = width * height;
        for (j = 0; j < size; ++j) {
            pixels[j] = 0;
        }
        njSetTextureInfo(info, pixels, RECTANGLE_ARGB4444, width, height);
        njSetTextureName(&names[i], info, global_index,
                         TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX);
    }
    list->textures = names;
    list->count = count;
    njLoadTexture(list);
    return list;
#else
    int clear;
    TextureList *list;
    unsigned short *pixels;
    int j;
    unsigned i;
    int tail_offset;
    TextureName *names;
    int size;
    int width;
    int pair_limit;
    int height;
    TextureInfo *info;
    unsigned buffer_offset;
    TextureName *name;
    int size_plus_one;
    int offset;
    int blank;
    unsigned global_index;
    unsigned attr;

    list = syMalloc(sizeof(TextureList));
    names = syMalloc(NAME_BYTES(count));
    i = 0;
    if (i < count) {
        name = TEXTURE_AT(names, i);
        buffer_offset = 0;
        do {
            width = *(int *)((char *)&buffers->width + buffer_offset);
            height = *(int *)((char *)&buffers->height + buffer_offset);
            global_index =
                *(unsigned *)((char *)&buffers->global_index + buffer_offset);
            info = syMalloc(sizeof(TextureInfo));
            pixels =
                *(unsigned short **)((char *)&buffers->pixels + buffer_offset);
            attr = TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX;
            size = width * height;
            j = 0;
            if (size > 0) {
                pair_limit = size - 2;
                size_plus_one = size + 1;
                if (size_plus_one + minus_one() > 2) {
                    offset = 0;
                    clear = 0;
                    do {
                        *(unsigned short *)((char *)pixels + offset) = clear;
                        ((unsigned short *)((char *)pixels + offset))[1] =
                            clear;
                        j += 2;
                        offset += 2 * sizeof(unsigned short);
                    } while (j < pair_limit);
                }
                /* the goto puts the remainder loop's setup after the return,
                 * where the original's code has it */
                goto remainder;
                do {
                    *(unsigned short *)((char *)pixels + tail_offset) = blank;
                    ++j;
                    tail_offset += sizeof(unsigned short);
                test_tail:;
                } while (j < size);
            }
            njSetTextureInfo(info, pixels, RECTANGLE_ARGB4444, width, height);
            njSetTextureName(name, info, global_index, attr);
            ++i;
            buffer_offset += sizeof(TextureBuffer);
            ++name;
        } while (i < count);
    }
    list->textures = names;
    list->count = count;
    njLoadTexture(list);
    return list;
remainder:
    tail_offset = j * 2;
    blank = 0;
    goto test_tail;
#endif
}

#ifdef __MWERKS__
#pragma pop
#endif
