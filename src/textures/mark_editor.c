/* the six sheets the graffiti editor and gallery draw their sprites from */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(markedit_00_set_000, 6) = {
    IMAGE(0x000000), IMAGE(0x080020), IMAGE(0x090840),
    IMAGE(0x0d1060), IMAGE(0x111880), IMAGE(0x1520a0),
};

TextureBinding markedit_00_textures[] = {BIND_LIST(markedit_00_set_000),
                                         {0, 0}};
