#include "stages/place56.h"

int stage5_object_types[20];

#define SET_MOTION(offset)                                                     \
    p->data.motion = STAGE_MOTION(offset);                                     \
    p->flags |= PLACEMENT_MOTION;                                              \
    stage5_object_types[id] = STAGE_SPECIAL

void init_stage5_objects(Task *task)
{
    int cell, id;
    TaskPlacement *p;

    for (cell = 0; cell < STAGE5_CELL_COUNT; ++cell) {
        p = stage5_group4_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                id = p->index;
#ifdef NONMATCHING
                if (!PLACEMENT_INDEX(id, stage5_object_types)) {
                    ++p;
                    continue;
                }
#endif
                switch (id) {
                case BANTAM_BARRIER:
                    SET_MOTION(0x154544);
                    break;
                case BANTAM_GATE:
                    SET_MOTION(0x1545e8);
                    break;
                case BANTAM_SWING_A:
                    SET_MOTION(0x156c58);
                    break;
                case BANTAM_SWING_B:
                    SET_MOTION(0x1592c8);
                    break;
                case BANTAM_AREA:
                    stage5_object_types[id] = STAGE_PARENT;
                    break;
                default:
                    stage5_object_types[id] = STAGE_LINKED;
                    break;
                }
                ++p;
            }
        }
    }
}
