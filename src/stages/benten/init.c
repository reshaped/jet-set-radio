#include "stages/benten/district.h"

float stage3_saved_range_c, stage3_saved_distance, stage3_saved_range_a;

#define MOTION(id, offset)                                                     \
    case id:                                                                   \
        (*list)->data.motion = STAGE_MOTION(STAGE3_OFFSET(offset));            \
        (*list)->flags |= PLACEMENT_MOTION;                                    \
        break

/* init_stage3_objects walks stage3_group3_cells, then stage3_group5_cells.
 * each walk steps a byte offset beside the cell, as the original's loops do.
 * copy propagation and strength reduction are off for the file's one
 * function */
#pragma opt_propagation off
#pragma opt_strength_reduction off
void init_stage3_objects(Task *task)
{
    int cell;
    int offset3;
    Stage3Placement **list;
    Motion *motion;
    int offset5;

    cell = 0;
    if (cell < STAGE3_CELL_COUNT) {
        offset3 = 0;
        do {
            list =
                *(Stage3Placement ***)((char *)stage3_group3_cells + offset3);
            if (list) {
                while (*list) {
                    switch ((*list)->index) {
                        MOTION(BENTEN_CONTACT_A, 0x298ee0);
                        MOTION(BENTEN_ANIMATED_A, 0x299114);
                        MOTION(BENTEN_ANIMATED_B, 0x299348);
                        MOTION(BENTEN_BLINK_A, 0x299798);
                        MOTION(BENTEN_BLINK_B, 0x299be8);
                        MOTION(BENTEN_PROXIMITY, 0x299c98);
                        MOTION(BENTEN_ANIMATED_F, 0x29b9b0);
                        MOTION(BENTEN_LOOP, 0x29c590);
                        MOTION(BENTEN_CONTACT_B, 0x29faa8);
                        MOTION(BENTEN_ANIMATED_G, 0x2a0dec);
                        MOTION(BENTEN_FLYING_A, 0x2a1164);
                        MOTION(BENTEN_FLYING_B, 0x2a1498);
                        MOTION(BENTEN_FLYING_C, 0x2a1934);
                        MOTION(BENTEN_FLYING_D, 0x2a2270);
                        MOTION(BENTEN_FLYING_E, 0x2a2a44);
                        MOTION(BENTEN_FLYING_F, 0x2a3218);
                        MOTION(BENTEN_BODY_LOOP, 0x2a4ec0);
                        MOTION(BENTEN_ANIMATED_H, 0x2a5130);
                        MOTION(BENTEN_BILLBOARD_A, 0x2a1970);
                        MOTION(BENTEN_BILLBOARD_B, 0x2a19ac);
                        MOTION(BENTEN_BILLBOARD_C, 0x2a19e8);
                        MOTION(BENTEN_SWING, 0x29c710);
                    /* BENTEN_ANIMATED_C and _D share _E's motion */
                    case BENTEN_ANIMATED_C:
                    case BENTEN_ANIMATED_D:
                        MOTION(BENTEN_ANIMATED_E, 0x29a008);
                        MOTION(BENTEN_FLYING_G, 0x2a5f58);
                        MOTION(BENTEN_FLYING_H, 0x2a6d80);
                    }
                    ++list;
                }
            }
            ++cell;
            offset3 += sizeof(*stage3_group3_cells);
        } while (cell < STAGE3_CELL_COUNT);
    }

    cell = 0;
    if (cell < STAGE3_CELL_COUNT) {
        motion = STAGE_MOTION(STAGE3_OFFSET(0x2a72e8));
        offset5 = 0;
        do {
            list =
                *(Stage3Placement ***)((char *)stage3_group5_cells + offset5);
            if (list) {
                while (*list) {
                    switch ((*list)->index) {
                    case BENTEN_BREAKABLE:
                        (*list)->data.motion = motion;
                        (*list)->flags |= PLACEMENT_MOTION;
                        break;
                    }
                    ++list;
                }
            }
            ++cell;
            offset5 += sizeof(*stage3_group5_cells);
        } while (cell < STAGE3_CELL_COUNT);
    }
    stage3_saved_range_a = range_a_limit;
    stage3_saved_distance = stage_distance_limit;
    stage3_saved_range_c = range_c_limit;
}
