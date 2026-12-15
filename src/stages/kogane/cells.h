#ifndef JGR_STAGE2_CELLS_H
#define JGR_STAGE2_CELLS_H

#include "stages/stage_cells.h"
#include "stages/models.h"
#include "stages/placements.h"
#include "stages/maps.h"

/* the placement of groups 0 and 2, which scale their models. collision
 * holds the collision group init_stage2_collision creates for a group 2
 * placement in a split cell */
typedef struct {
    int index;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    unsigned flags;
    CollisionGroup *collision;
    Task *task;
} ScaledPlacement;

/* the placement of groups 1, 3, 4 and 6, which carries no scale */
typedef StageObjectPlacement Stage2Placement;

/* a row of group 0 scenery drawn whichever cell the camera is in.
 * draw_stage2_cells draws it only while the stage has a backdrop */
extern ScaledPlacement *stage2_special;

/* each cell's row of placements in stage_buffer, or null for a cell without
 * a row */
extern ScaledPlacement *stage2_group0_cells[STAGE2_CELL_COUNT],
    *stage2_group2_cells[STAGE2_CELL_COUNT];
extern Stage2Placement *stage2_group1_cells[STAGE2_CELL_COUNT],
    *stage2_group3_cells[STAGE2_CELL_COUNT];
extern Stage2Placement *stage2_group4_cells[STAGE2_CELL_COUNT];

/* the cells whose group 2 and group 3 rows the mission chooses. a set bit i
 * in select_stage2_cells's mask gives stage2_split_cells[i] its _b rows. a
 * clear bit gives it its _a rows */
#define STAGE2_SPLIT_CELL_COUNT 7
extern int stage2_split_cells[STAGE2_SPLIT_CELL_COUNT];
extern ScaledPlacement *stage2_split_group2_a[STAGE2_SPLIT_CELL_COUNT],
    *stage2_split_group2_b[STAGE2_SPLIT_CELL_COUNT];
extern Stage2Placement *stage2_split_group3_a[STAGE2_SPLIT_CELL_COUNT],
    *stage2_split_group3_b[STAGE2_SPLIT_CELL_COUNT];

/* the emitter ignores sound, which it takes only to fit Stage2Factory */
Task *create_stage2_emitter(Task *parent, Stage2Placement *placement,
                            int sound);

/* update_stage2_sound plays its sound at this point, and measures the
 * camera's distance from it */
extern Vec3 stage2_sound_position;

#endif
