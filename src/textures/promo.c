/* the promo's first read loads this list with the main font, before its
 * replay (archives/requests.c) */
#include "textures/lists.h"
#include "textures/archives.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(promo_00_set_000, 1) = {IMAGE(0x000000)};

TextureBinding promo_00_textures[] = {BIND_LIST(promo_00_set_000), {0, 0}};
