#include "task/task.h"
#include "task/attract_readiness.h"
#include "stages/benten/district.h"

void init_stage3_attract(Task *parent)
{
}

void finish_stage3_attract(Task *parent)
{
}

void switch_stage3_zone(Task *parent, int quad_index, unsigned result)
{
    switch (quad_index) {
    case 10:
    case 11:
    case 12:
    case 13:
        /* release_area_textures and load_area_textures take an index into
         * stage3_zone_loads, Benten's two texture zones. crossing forward
         * trades zone 0 for zone 1 */
        if (result & QUAD_FORWARD) {
            release_area_textures(0);
            load_area_textures(parent, 1);
        } else {
            release_area_textures(1);
            load_area_textures(parent, 0);
        }
        break;
    }
}
