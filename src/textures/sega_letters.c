/* the images menu/logo_sequence.c draws its logo pages from */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

enum { LOGO_PAGE_BYTES = 0x10820 };

DEFINE_LIST(segalogo_01_set_000, 4) = {
    IMAGE(0x000000),
    IMAGE(LOGO_PAGE_BYTES),
    IMAGE(2 * LOGO_PAGE_BYTES),
    IMAGE(3 * LOGO_PAGE_BYTES),
};

TextureBinding segalogo_01_textures[] = {BIND_LIST(segalogo_01_set_000),
                                         {0, 0}};
