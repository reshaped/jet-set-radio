/* the jukebox draws with set 019 and its cover with 020. the garage
 * furniture draws with 007. menu/garage_display.c's models draw with 005, 016
 * and 018 */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(garage_02_set_000, 1) = {IMAGE(0x000000)};
DEFINE_LIST(garage_02_set_001, 1) = {IMAGE(0x004820)};
DEFINE_LIST(garage_02_set_002, 2) = {IMAGE(0x009040), IMAGE(0x00d860)};
DEFINE_LIST(garage_02_set_003, 2) = {IMAGE(0x00da80), IMAGE(0x0122a0)};
DEFINE_LIST(garage_02_set_004, 1) = {IMAGE(0x012340)};
DEFINE_LIST(garage_02_set_005, 1) = {IMAGE(0x0180c0)};
DEFINE_LIST(garage_02_set_006, 1) = {IMAGE(0x018e40)};
DEFINE_LIST(garage_02_set_007, 1) = {IMAGE(0x01ebc0)};
DEFINE_LIST(garage_02_set_008, 28) = {
    IMAGE(0x02f3e0), IMAGE(0x035160), IMAGE(0x039980), IMAGE(0x03a700),
    IMAGE(0x040480), IMAGE(0x041200), IMAGE(0x041f80), IMAGE(0x043d00),
    IMAGE(0x044a80), IMAGE(0x046800), IMAGE(0x048580), IMAGE(0x049300),
    IMAGE(0x04b080), IMAGE(0x04ce00), IMAGE(0x04eb80), IMAGE(0x050900),
    IMAGE(0x050c80), IMAGE(0x051a00), IMAGE(0x053780), IMAGE(0x0737a0),
    IMAGE(0x0837c0), IMAGE(0x08b7e0), IMAGE(0x08c560), IMAGE(0x08d2e0),
    IMAGE(0x0a3060), IMAGE(0x0b8de0), IMAGE(0x018e40), IMAGE(0x0bab60),
};
DEFINE_LIST(garage_02_set_009, 2) = {IMAGE(0x0122a0), IMAGE(0x0bc8e0)};
DEFINE_LIST(garage_02_set_010, 1) = {IMAGE(0x0c2660)};
DEFINE_LIST(garage_02_set_011, 1) = {IMAGE(0x0c2660)};
DEFINE_LIST(garage_02_set_012, 1) = {IMAGE(0x0c2660)};
DEFINE_LIST(garage_02_set_013, 2) = {IMAGE(0x00d860), IMAGE(0x0c83e0)};
DEFINE_LIST(garage_02_set_014, 1) = {IMAGE(0x0ccc00)};
DEFINE_LIST(garage_02_set_015, 1) = {IMAGE(0x0d1420)};
DEFINE_LIST(garage_02_set_016, 1) = {IMAGE(0x0d5c40)};
DEFINE_LIST(garage_02_set_017, 1) = {IMAGE(0x0d79c0)};
DEFINE_LIST(garage_02_set_018, 1) = {IMAGE(0x0d5c40)};
DEFINE_LIST(garage_02_set_019, 1) = {IMAGE(0x0dc1e0)};
DEFINE_LIST(garage_02_set_020, 1) = {IMAGE(0x11ca00)};
DEFINE_LIST(garage_02_set_021, 1) = {IMAGE(0x11e220)};
DEFINE_LIST(garage_02_set_022, 1) = {IMAGE(0x122a40)};

#define BIND(id) BIND_LIST(garage_02_set_##id)

TextureBinding garage_02_textures[] = {
    BIND(000), BIND(001), BIND(002), BIND(003), BIND(004), BIND(005),
    BIND(006), BIND(007), BIND(008), BIND(009), BIND(010), BIND(011),
    BIND(012), BIND(013), BIND(014), BIND(015), BIND(016), BIND(017),
    BIND(018), BIND(019), BIND(020), BIND(021), BIND(022), {0, 0}};
