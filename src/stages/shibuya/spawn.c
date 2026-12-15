#pragma opt_strength_reduction off
#pragma opt_common_subs off
#pragma opt_propagation off
#include "stages/models.h"
#include "stages/shibuya/spawn.h"
#include "stages/bounce_prop.h"

Stage1Factory stage1_factories[STAGE1_OBJECT_COUNT];
int stage1_factory_sounds[STAGE1_OBJECT_COUNT];
int stage1_return_pending;

#define SET_FACTORY(factory, sound)                                            \
    stage1_factories[id] = (factory);                                          \
    stage1_factory_sounds[id] = (sound)

void init_stage1_factories(Task *task)
{
    int cell = 0, id;
    StageObjectPlacement **list, *p;

    stage1_return_pending = 0;
    if (cell < STAGE1_CELL_COUNT) {
        int offset = 0;
        do {
            list = *(StageObjectPlacement ***)((char *)stage1_group4_cells +
                                               offset);
            if (list) {
                while ((p = *list) != 0) {
                    id = p->index;
                    switch (id) {
                    case SHIBUYA_TURN:
                        SET_FACTORY(create_stage1_turn_prop, -1);
                        (*list)->data.motion = stage1_motion_0;
                        (*list)->flags |= PLACEMENT_MOTION;
                        break;
                    case SHIBUYA_KEYED:
                        SET_FACTORY(create_key_prop, -1);
                        (*list)->data.track = stage1_track;
                        (*list)->flags |= PLACEMENT_TRACK;
                        break;
                    case SHIBUYA_TRACK:
                        SET_FACTORY(create_stage1_track, 31);
                        (*list)->data.track = stage1_one_way_track;
                        (*list)->flags |= PLACEMENT_TRACK;
                        break;
                    case SHIBUYA_TWO_WAY:
                        SET_FACTORY(create_two_way_prop, 27);
                        (*list)->data.motion = stage1_motion_1;
                        (*list)->flags |= PLACEMENT_MOTION;
                        break;
                    case 23:
                    case 24:
                    case 25:
                    case 26:
                        SET_FACTORY(create_stage1_motion_prop, 7);
                        (*list)->data.motion = stage1_motion_2;
                        (*list)->flags |= PLACEMENT_MOTION;
                        break;
                    case SHIBUYA_SWING_A:
                    case SHIBUYA_SWING_B:
                    case SHIBUYA_SWING_C:
                    case SHIBUYA_SWING_D:
                        SET_FACTORY(create_stage1_swing, 5);
                        break;
                    case SHIBUYA_GATE:
                        SET_FACTORY(create_stage1_gate, -1);
                        break;
                    case 12:
                        SET_FACTORY(create_bounce_prop, 31);
                        break;
                    case 13:
                        SET_FACTORY(create_bounce_prop, 32);
                        break;
                    case 14:
                        SET_FACTORY(create_bounce_prop, 33);
                        break;
                    case 15:
                        SET_FACTORY(create_bounce_prop, 28);
                        break;
                    case 5:
                    case 16:
                    case 17:
                    case 18:
                    case 19:
                        SET_FACTORY(create_stage1_bounce_prop, 8);
                        break;
                    case 4:
                    case 10:
                    case 20:
                    case 21:
                    case 27:
                        SET_FACTORY(create_bounce_prop, 32);
                        break;
                    case 22:
                        SET_FACTORY(create_bounce_prop, 27);
                        break;
                    default:
                        if (id >= 0 && id < STAGE1_OBJECT_COUNT) {
                            SET_FACTORY(0, -1);
                        }
                        break;
                    }
                    ++list;
                }
            }
            ++cell;
            offset += sizeof(stage1_group4_cells[0]);
        } while (cell < STAGE1_CELL_COUNT);
    }
}
