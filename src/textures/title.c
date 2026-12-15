/* menu/title_data.c puts this list at index 1 of title_textures */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(title_01_set_000, 1) = {IMAGE(0x000000)};

TextureBinding title_01_textures[] = {BIND_LIST(title_01_set_000), {0, 0}};
