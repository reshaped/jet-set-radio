#include "draw/texture_buffer.h"
#include "task/pool.h"

/* ARGB4444_RGB is an ARGB4444 pixel's color bits. ARGB4444_OPAQUE_INK is full
 * alpha and the low bit of each color */
#define ARGB4444_RGB 0xfff
#define ARGB4444_OPAQUE_INK 0xf111

TextureMemory texture_memory[TEXTURE_CAPACITY];

/* release_texture_buffers and clear_texture_buffer step a byte offset beside
 * each index, as the original's loops do */
#pragma opt_strength_reduction off
void release_texture_buffers(TextureList *list)
{
    if (list) {
        TextureName *names = list->textures;
        unsigned count = list->count;
        unsigned i, offset;
        njReleaseTexture(list);
        i = 0;
        if (i < count) {
            offset = 0;
            do {
                /* a name's first word is its filename, here the TextureInfo
                 * that create_texture_buffers allocated */
                syFree(*(void **)((char *)names + offset));
                ++i;
                offset += sizeof(TextureName);
            } while (i < count);
        }
        syFree(names);
        syFree(list);
    }
}

#pragma opt_common_subs off
#pragma opt_unroll_loops off
void clear_texture_buffer(TextureList *list, unsigned index)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned short *pixels = TEXINFO_PIXELS(info);
    int i, tail_offset, blank;
    int size = TEXINFO_WIDTH(info) * TEXINFO_HEIGHT(info);
    i = 0;
    if (i < size) {
        int pair_limit = size - 2;
        if (size > 2) {
            int offset = 0;
            int clear = 0;
            do {
                *(unsigned short *)((char *)pixels + offset) = clear;
                ((unsigned short *)((char *)pixels + offset))[1] = clear;
                i += 2;
                offset += 2 * sizeof(unsigned short);
            } while (i < pair_limit);
        }
        /* clear two pixels a pass while more than two remain, then the rest
         * one at a time. the goto puts the remainder loop's setup after the
         * return, where the original's code has it */
        goto remainder;
        do {
            *(unsigned short *)((char *)pixels + tail_offset) = blank;
            ++i;
            tail_offset += sizeof(unsigned short);
        test_tail:;
        } while (i < size);
    }
    njSetTexture(list);
    njReLoadTextureNum(index, pixels, TEXTURE_MEMORY, 0);
    return;
remainder:
    tail_offset = i * sizeof(unsigned short);
    blank = 0;
    goto test_tail;
}

#pragma opt_strength_reduction on
#pragma opt_common_subs on
#pragma opt_unroll_loops on

void mask_texture_buffer(TextureList *list, unsigned index)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned short *pixels = TEXINFO_PIXELS(info);
    int size = TEXINFO_WIDTH(info) * TEXINFO_HEIGHT(info);
    int i;
    njSetTexture(list);
    njReadTextureNum(index, pixels);
    for (i = 0; i < size; ++i) {
        if (pixels[i] & ARGB4444_RGB) {
            pixels[i] |= ARGB4444_OPAQUE_INK;
        } else {
            pixels[i] = 0;
        }
    }
    njReLoadTextureNum(index, pixels, TEXTURE_MEMORY, 0);
}

void upload_texture_buffer(TextureList *list, unsigned index)
{
    TextureInfo *info = TEXTURE_AT(list->textures, index)->filename;
    unsigned short *pixels = TEXINFO_PIXELS(info);
    njSetTexture(list);
    njReLoadTextureNum(index, pixels, TEXTURE_MEMORY, 0);
}
