/* the opening's warning screens. draw_controller_warning draws image 0,
 * draw_space_warning 1 and draw_card_warning 2 */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(segalogo_00_set_000, 3) = {IMAGE(0x000000), IMAGE(0x040820),
                                       IMAGE(0x081040)};

TextureBinding segalogo_00_textures[] = {BIND_LIST(segalogo_00_set_000),
                                         {0, 0}};
