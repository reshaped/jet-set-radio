#include <assert.h>
#include <stdlib.h>
#include "draw/texture_buffer.h"
#include "task/pool.h"

#define BUFFERS 10
#define ROW_PIXELS 12
#define FIRST_INDEX 50
#define GUARD_PIXEL 123

static TextureList *loaded;
static unsigned named;

void *syMalloc(unsigned size)
{
    return calloc(1, size ? size : 1);
}

void njSetTextureInfo(TextureInfo *info, unsigned short *pixels, int type,
                      int width, int height)
{
    assert(type == RECTANGLE_ARGB4444);
    info->pixels = pixels;
    info->width = width;
    info->height = height;
}

void njSetTextureName(TextureName *name, void *info, unsigned id,
                      unsigned flags)
{
    assert(flags == (TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX));
    assert(id == FIRST_INDEX + named);
    ++named;
    name->filename = info;
}

int njLoadTexture(TextureList *list)
{
    loaded = list;
    return 0;
}

int main(void)
{
    TextureBuffer buffers[BUFFERS];
    unsigned short pixels[BUFFERS][ROW_PIXELS];
    unsigned i, j;
    TextureList *list = create_texture_buffers(NULL, 0);
    assert(list == loaded && !list->count && !named);
    free(list->textures);
    free(list);

    /* buffer i spans i pixels, one pixel into its row. creation clears those
     * pixels and no others */
    for (i = 0; i < BUFFERS; ++i) {
        int height = (i > 0 && i % 2 == 0) ? 2 : 1;
        buffers[i] =
            (TextureBuffer){i / height, height, FIRST_INDEX + i, pixels[i] + 1};
        for (j = 0; j < ROW_PIXELS; ++j) {
            pixels[i][j] = GUARD_PIXEL;
        }
    }
    list = create_texture_buffers(buffers, BUFFERS);
    assert(list == loaded && list->count == BUFFERS && named == BUFFERS);
    for (i = 0; i < BUFFERS; ++i) {
        TextureInfo *info = list->textures[i].filename;
        assert(info->width == buffers[i].width &&
               info->height == buffers[i].height);
        assert(info->pixels == buffers[i].pixels);
        for (j = 0; j < ROW_PIXELS; ++j) {
            assert(pixels[i][j] == (j && j <= i ? 0 : GUARD_PIXEL));
        }
        free(info);
    }
    free(list->textures);
    free(list);
    return 0;
}
