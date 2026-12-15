/* stages/final/models.c gives the final stage's models their lists from
 * here. the background takes set 029 */
#include "textures/lists.h"
#include "textures/archives.h"
#include "textures/interface.h"

#define IMAGE(offset) (demo_buffer + (offset))

DEFINE_LIST(stagelast_00_set_000, 4) = {
    IMAGE(0x000000),
    IMAGE(0x015d80),
    IMAGE(0x016b00),
    IMAGE(0x017880),
};
DEFINE_LIST(stagelast_00_set_001, 4) = {
    IMAGE(0x019600),
    IMAGE(0x015d80),
    IMAGE(0x016b00),
    IMAGE(0x02f380),
};
DEFINE_LIST(stagelast_00_set_002, 17) = {
    IMAGE(0x031100), IMAGE(0x031d20), IMAGE(0x032940), IMAGE(0x033560),
    IMAGE(0x034180), IMAGE(0x034da0), IMAGE(0x0359c0), IMAGE(0x0365e0),
    IMAGE(0x037200), IMAGE(0x037e20), IMAGE(0x038a40), IMAGE(0x039660),
    IMAGE(0x03a280), IMAGE(0x03aea0), IMAGE(0x03bac0), IMAGE(0x03c6e0),
    IMAGE(0x03d300),
};
DEFINE_LIST(stagelast_00_set_003, 3) = {IMAGE(0x03e080), IMAGE(0x03e8a0),
                                        IMAGE(0x03d300)};
DEFINE_LIST(stagelast_00_set_004, 1) = {IMAGE(0x03f0c0)};
DEFINE_LIST(stagelast_00_set_005, 1) = {IMAGE(0x03f0c0)};
DEFINE_LIST(stagelast_00_set_006, 1) = {IMAGE(0x016b00)};
DEFINE_LIST(stagelast_00_set_007, 1) = {IMAGE(0x016b00)};
DEFINE_LIST(stagelast_00_set_008, 1) = {IMAGE(0x044e40)};
DEFINE_LIST(stagelast_00_set_009, 1) = {IMAGE(0x044e40)};
DEFINE_LIST(stagelast_00_set_010, 8) = {
    IMAGE(0x046660), IMAGE(0x047e80), IMAGE(0x0496a0), IMAGE(0x04aec0),
    IMAGE(0x044e40), IMAGE(0x04c6e0), IMAGE(0x04df00), IMAGE(0x04f720),
};
DEFINE_LIST(stagelast_00_set_011, 1) = {IMAGE(0x046660)};
DEFINE_LIST(stagelast_00_set_012, 1) = {IMAGE(0x04aec0)};
DEFINE_LIST(stagelast_00_set_013, 1) = {IMAGE(0x044e40)};
DEFINE_LIST(stagelast_00_set_014, 1) = {IMAGE(0x046660)};
DEFINE_LIST(stagelast_00_set_015, 1) = {IMAGE(0x044e40)};
DEFINE_LIST(stagelast_00_set_016, 1) = {IMAGE(0x046660)};
DEFINE_LIST(stagelast_00_set_017, 1) = {IMAGE(0x050f40)};
DEFINE_LIST(stagelast_00_set_018, 1) = {IMAGE(0x050f40)};
DEFINE_LIST(stagelast_00_set_019, 1) = {IMAGE(0x050f40)};
DEFINE_LIST(stagelast_00_set_020, 1) = {IMAGE(0x050f40)};
DEFINE_LIST(stagelast_00_set_021, 3) = {IMAGE(0x056cc0), IMAGE(0x06ca40),
                                        IMAGE(0x0827c0)};
DEFINE_LIST(stagelast_00_set_022, 2) = {IMAGE(0x088540), IMAGE(0x09e2c0)};
DEFINE_LIST(stagelast_00_set_023, 4) = {
    IMAGE(0x056cc0),
    IMAGE(0x06ca40),
    IMAGE(0x0827c0),
    IMAGE(0x0a4040),
};
DEFINE_LIST(stagelast_00_set_024, 2) = {IMAGE(0x0a9dc0), IMAGE(0x0bfb40)};
DEFINE_LIST(stagelast_00_set_025, 3) = {IMAGE(0x0d58c0), IMAGE(0x0a9dc0),
                                        IMAGE(0x0bfb40)};
DEFINE_LIST(stagelast_00_set_026, 2) = {IMAGE(0x0a9dc0), IMAGE(0x0bfb40)};
DEFINE_LIST(stagelast_00_set_027, 12) = {
    IMAGE(0x0eb640), IMAGE(0x0ed3c0), IMAGE(0x0ee140), IMAGE(0x0a9dc0),
    IMAGE(0x103ec0), IMAGE(0x109c40), IMAGE(0x11f9c0), IMAGE(0x135740),
    IMAGE(0x056cc0), IMAGE(0x0827c0), IMAGE(0x14b4c0), IMAGE(0x155f8c),
};
DEFINE_LIST(stagelast_00_set_028, 3) = {IMAGE(0x0d58c0), IMAGE(0x0a9dc0),
                                        IMAGE(0x0bfb40)};
DEFINE_LIST(stagelast_00_set_029, 12) = {
    IMAGE(0x156d0c), IMAGE(0x15ca8c), IMAGE(0x17280c), IMAGE(0x18858c),
    IMAGE(0x18a30c), IMAGE(0x18c08c), IMAGE(0x18de0c), IMAGE(0x18fb8c),
    IMAGE(0x19190c), IMAGE(0x19368c), IMAGE(0x19540c), IMAGE(0x1954ac),
};

#define BIND(id) BIND_LIST(stagelast_00_set_##id)

TextureBinding stagelast_00_textures[] = {
    BIND(000), BIND(001), BIND(002), BIND(003), BIND(004), BIND(005), BIND(006),
    BIND(007), BIND(008), BIND(009), BIND(010), BIND(011), BIND(012), BIND(013),
    BIND(014), BIND(015), BIND(016), BIND(017), BIND(018), BIND(019), BIND(020),
    BIND(021), BIND(022), BIND(023), BIND(024), BIND(025), BIND(026), BIND(027),
    BIND(028), BIND(029), {0, 0}};
