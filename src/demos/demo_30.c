/* DEMO30.AFS's texture lists */
#include "sets.h"

TEXTURE_SET(set_00, 1) = {INIT_NAMES_AND_LIST(set_00), {IMAGE(0x000000)}};
TEXTURE_SET(set_01, 1) = {INIT_NAMES_AND_LIST(set_01), {IMAGE(0x100020)}};
TEXTURE_SET(set_02, 1) = {INIT_NAMES_AND_LIST(set_02), {IMAGE(0x200040)}};

TextureBinding demo_30_textures[] = {
    BIND(set_00), BIND(set_01), BIND(set_02), {0, 0}};
