#include "archives/buffers.h"
#include "textures/texture.h"
#include "menu/garage_map.h"

#define MODEL(offset) ((Model **)(demo_buffer + (offset)))
#define MOTION(offset) ((Motion **)(demo_buffer + (offset)))

Model **garage_map_anchors[GRIND_CITY_MARKERS] = {
    MODEL(0x114), MODEL(0x124), MODEL(0x118), MODEL(0x11c), MODEL(0x120),
    MODEL(0x128), MODEL(0x12c), MODEL(0x130), MODEL(0x134),
};
/* nothing reads garage_map_positions */
Vec3 garage_map_positions[3] = {
    {40.0F, -120.0F, -1000.0F},
    {260.0F, 90.0F, -1000.0F},
    {-340.0F, 90.0F, -1000.0F},
};
GarageMapModels garage_map_models = {{
    MODEL(0x150),
    MODEL(0x150),
    MODEL(0x158),
    MODEL(0x15c),
    MODEL(0x160),
    MODEL(0x158),
    MODEL(0x15c),
    MODEL(0x160),
    MODEL(0x168),
}};
GarageMapMotions garage_map_motions = {{
    MOTION(0x180),
    MOTION(0x180),
    MOTION(0x188),
    MOTION(0x18c),
    MOTION(0x190),
    MOTION(0x188),
    MOTION(0x18c),
    MOTION(0x190),
    MOTION(0x198),
}};
