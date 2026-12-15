#ifndef JGR_STAGE1_SPAWN_H
#define JGR_STAGE1_SPAWN_H

#include "stages/draw.h"
#include "stages/stage_cells.h"

/* group 4 placement indexes. a SHIBUYA_KEYED prop's parent is the stage
 * task. every other prop's parent is the TASK_STAGE_EFFECTS task */
enum ShibuyaProp {
    SHIBUYA_TURN = 0,
    SHIBUYA_KEYED = 1,
    SHIBUYA_TRACK = 2,
    SHIBUYA_TWO_WAY = 3,
    SHIBUYA_SWING_A = 6,
    SHIBUYA_SWING_B = 7,
    SHIBUYA_SWING_C = 8,
    SHIBUYA_SWING_D = 9,
    SHIBUYA_GATE = 11
};

enum { STAGE1_OBJECT_COUNT = 28 };

/* a factory spawns a group 4 placement's task. it returns null when no task
 * ID in its range is free. the task keeps placement. its destructor clears
 * placement->task. each factory but create_key_prop stores sound as its
 * prop's sound_id */
typedef Task *(*Stage1Factory)(Task *parent, StageObjectPlacement *placement,
                               int sound);

/* each table is indexed by a group 4 placement's index, which must be below
 * STAGE1_OBJECT_COUNT */
extern Stage1Factory stage1_factories[STAGE1_OBJECT_COUNT];
extern int stage1_factory_sounds[STAGE1_OBJECT_COUNT];
/* draw_stage1_cells sets this while the skater has a view_region. the first
 * draw_stage1_cells after the region is gone clears it. that draw also
 * draws cells 1, 2 and 23, each with the cells it sees */
extern int stage1_return_pending;

/* fill the factory tables for each index a placement in stage1_group4_cells
 * holds. store in each placement's data the motion or track its prop plays.
 * clear stage1_return_pending. call it before spawn_stage1_group4 */
void init_stage1_factories(Task *task);
/* forget each group 4 and group 7 placement's task without deleting it */
void clear_stage1_objects(Task *task);
/* delete every cell's NPC group and its group 4 and group 7 tasks */
void delete_stage1_objects(Task *task);
void change_stage1_objects(Task *task, int cell, int old);
void draw_stage1_cells(Task *task);

Task *create_stage1_turn_prop(Task *parent, StageObjectPlacement *placement,
                              int sound);
Task *create_key_prop(Task *parent, StageObjectPlacement *placement, int sound);
Task *create_stage1_track(Task *parent, StageObjectPlacement *placement,
                          int sound);
Task *create_two_way_prop(Task *parent, StageObjectPlacement *placement,
                          int sound);
Task *create_stage1_motion_prop(Task *parent, StageObjectPlacement *placement,
                                int sound);
Task *create_stage1_swing(Task *parent, StageObjectPlacement *placement,
                          int sound);
Task *create_stage1_gate(Task *parent, StageObjectPlacement *placement,
                         int sound);
Task *create_stage1_bounce_prop(Task *parent, StageObjectPlacement *placement,
                                int sound);

#endif
