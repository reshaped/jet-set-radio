/* the six sheets the garage's menus draw their sprites from */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(garage_00_set_000, 6) = {
    IMAGE(0x000000), IMAGE(0x040820), IMAGE(0x0c0840),
    IMAGE(0x140860), IMAGE(0x160880), IMAGE(0x1a10a0),
};

TextureBinding garage_00_textures[] = {BIND_LIST(garage_00_set_000), {0, 0}};
