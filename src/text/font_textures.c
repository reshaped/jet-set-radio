#include "archives/buffers.h"
#include "text/font.h"

/* an archive read puts a font's member at demo_buffer, and the member holds
 * both pages. page 1 starts FONT_PAGE_1_OFFSET bytes in. no archive read
 * binds fonts 3 to 8 */
enum { FONT_PAGE_1_OFFSET = 0x10820 };
enum { FONT_PAGES = 2 };

#define FONT_TEXTURES(id)                                                      \
    static TextureName names_##id[FONT_PAGES] = {0};                           \
    TextureList font_##id = {names_##id, FONT_PAGES};                          \
    static void *images_##id[] = {demo_buffer,                                 \
                                  demo_buffer + FONT_PAGE_1_OFFSET};           \
    TextureBinding font_textures_##id[] = {{&font_##id, images_##id}, {0, 0}}

FONT_TEXTURES(0);
FONT_TEXTURES(1);
FONT_TEXTURES(2);
FONT_TEXTURES(3);
FONT_TEXTURES(4);
FONT_TEXTURES(5);
FONT_TEXTURES(6);
FONT_TEXTURES(7);
FONT_TEXTURES(8);
