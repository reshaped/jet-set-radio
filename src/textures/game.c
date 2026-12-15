/* the HUD draws its digits, health meter, spray cans and area messages from
 * these three images. a graffiti prompt's gesture models use them too */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(game_01_set_000, 3) = {IMAGE(0x000000), IMAGE(0x010820),
                                   IMAGE(0x015040)};

TextureBinding game_01_textures[] = {BIND_LIST(game_01_set_000), {0, 0}};
