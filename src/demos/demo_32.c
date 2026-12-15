/* DEMO32.AFS's texture lists */
#include "sets.h"

TEXTURE_SET(set_00, 2) = {INIT_NAMES_AND_LIST(set_00),
                          {IMAGE(0x000000), IMAGE(0x100020)}};

TextureBinding demo_32_textures[] = {BIND(set_00), {0, 0}};
