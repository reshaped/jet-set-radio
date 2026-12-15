/* the tutorial's pause menu draws its prompt from this image
 * (menu/pause_tutorial.c) */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(tutorial_01_set_000, 1) = {IMAGE(0x000000)};

TextureBinding tutorial_01_textures[] = {BIND_LIST(tutorial_01_set_000),
                                         {0, 0}};
