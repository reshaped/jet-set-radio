/* event/opening_logo.c and menu/logo.c draw their logos from these two
 * images */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(segalogo_03_set_000, 2) = {IMAGE(0x000000), IMAGE(0x080020)};

TextureBinding segalogo_03_textures[] = {BIND_LIST(segalogo_03_set_000),
                                         {0, 0}};
