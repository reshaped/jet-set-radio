#pragma opt_strength_reduction off
#pragma opt_common_subs off
#pragma opt_propagation off
#include "stages/models.h"
#include "stages/kogane/spawn.h"
#include "stages/bounce_prop.h"
#include "stages/animated_prop.h"

Stage2Factory stage2_factories[STAGE2_OBJECT_COUNT];
int stage2_factory_sounds[STAGE2_OBJECT_COUNT];
int stage2_object_types[STAGE2_OBJECT_COUNT];

#define SET_FACTORY(factory, sound, type)                                      \
    stage2_factories[id] = (factory);                                          \
    stage2_factory_sounds[id] = (sound);                                       \
    stage2_object_types[id] = (type)

#define SET_MOTION(number)                                                     \
    p->data.motion = stage2_motion_##number;                                   \
    p->flags |= PLACEMENT_MOTION

void init_stage2_factories(Task *task)
{
    enum {
        CELL_COUNT =
            sizeof(stage2_group3_cells) / sizeof(stage2_group3_cells[0])
    };
    int cell = 0, id;
    Stage2Placement *p;

    if (cell < CELL_COUNT) {
        int offset = 0;
        do {
            p = *(Stage2Placement **)((char *)stage2_group3_cells + offset);
            if (p) {
                while (placement_in_row(p)) {
                    id = p->index;
                    switch (id) {
                    case KOGANE_ONE_WAY:
                        SET_FACTORY(create_one_way_prop, -1, STAGE2_SINGLE);
                        SET_MOTION(2);
                        break;
                    case KOGANE_TILT:
                        SET_FACTORY(create_stage2_tilt, -1, STAGE2_SINGLE);
                        break;
                    case KOGANE_IMPACT:
                        SET_FACTORY(create_stage2_impact, 8, STAGE2_SINGLE);
                        break;
                    case KOGANE_EMITTER:
                        SET_FACTORY(create_stage2_emitter, 33, STAGE2_SINGLE);
                        break;
                    case KOGANE_HIT:
                        SET_FACTORY(create_stage2_hit_prop, 33, STAGE2_SINGLE);
                        break;
                    case KOGANE_TEXTURE:
                        SET_FACTORY(create_stage2_texture_prop, 33,
                                    STAGE2_SINGLE);
                        break;
                    case 42:
                        SET_FACTORY(create_animated_prop, -1, STAGE2_SINGLE);
                        SET_MOTION(4);
                        break;
                    case KOGANE_GROUP_ONE_WAY:
                        SET_FACTORY(create_one_way_group_prop, -1,
                                    STAGE2_SINGLE);
                        SET_MOTION(3);
                        break;
                    case 85:
                        SET_FACTORY(create_swing_prop, 39, STAGE2_SINGLE);
                        SET_MOTION(6);
                        break;
                    case 86:
                        SET_FACTORY(create_swing_prop, 39, STAGE2_SINGLE);
                        SET_MOTION(7);
                        break;
                    case 76:
                        SET_FACTORY(create_swing_prop, 39, STAGE2_SINGLE);
                        SET_MOTION(8);
                        break;
                    case KOGANE_FULL_SPEED_SWING:
                        SET_FACTORY(create_swing_prop, 39, STAGE2_SINGLE);
                        SET_MOTION(5);
                        break;
                    case KOGANE_SLOW_SWING:
                        SET_FACTORY(create_swing_prop, 37, STAGE2_SINGLE);
                        SET_MOTION(5);
                        break;
                    case KOGANE_MIRROR:
                        SET_FACTORY(create_stage2_mirror, 35, STAGE2_SINGLE);
                        SET_MOTION(0);
                        break;
                    case KOGANE_ONCE:
                        SET_FACTORY(create_once_prop, 35, STAGE2_SINGLE);
                        SET_MOTION(9);
                        break;
                    case 58:
                        SET_FACTORY(create_animated_prop, 39, STAGE2_SINGLE);
                        SET_MOTION(10);
                        break;
                    case KOGANE_TRACK:
                        SET_FACTORY(create_stage2_track_prop, 33,
                                    STAGE2_SINGLE);
                        p->data.track = stage2_track;
                        p->flags |= PLACEMENT_TRACK;
                        break;
                    case 37:
                    case 38:
                    case 39:
                    case 40:
                    case 41:
                        SET_FACTORY(create_knock_prop, 28, STAGE2_SINGLE);
                        break;
                    case 23:
                    case 24:
                    case 25:
                    case 26:
                        SET_FACTORY(create_bounce_prop, 30, STAGE2_LINKED);
                        break;
                    case 2:
                    case 6:
                    case 10:
                    case 11:
                    case 13:
                    case 14:
                    case 16:
                    case 22:
                    case 34:
                    case 43:
                    case 64:
                        SET_FACTORY(create_bounce_prop, 31, STAGE2_LINKED);
                        break;
                    case 27:
                    case 28:
                    case 29:
                    case 66:
                        SET_FACTORY(create_bounce_prop, 31, STAGE2_LINKED);
                        break;
                    case 67:
                        SET_FACTORY(create_bounce_prop, 27, STAGE2_LINKED);
                        break;
                    case 61:
                        SET_FACTORY(create_bounce_prop, 28, STAGE2_LINKED);
                        break;
                    case 15:
                    case 35:
                    case 36:
                    case 62:
                    case 63:
                    case 65:
                    case 70:
                    case 88:
                    case 89:
                        SET_FACTORY(create_light_prop, 31, STAGE2_LINKED);
                        break;
                    case 3:
                    case 12:
                    case 20:
                    case 21:
                    case 90:
                        SET_FACTORY(create_light_prop, 27, STAGE2_LINKED);
                        break;
                    case 59:
                    case 60:
                        SET_FACTORY(create_stage2_bounce, 31, STAGE2_SINGLE);
                        break;
                    default:
                        if (id >= 0 && id < STAGE2_OBJECT_COUNT) {
                            SET_FACTORY(0, -1, STAGE2_PARENT);
                        }
                        break;
                    }
                    ++p;
                }
            }
            ++cell;
            offset += sizeof(stage2_group3_cells[0]);
        } while (cell < CELL_COUNT);
    }
}
