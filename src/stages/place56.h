#ifndef JGR_STAGE_PLACE56_H
#define JGR_STAGE_PLACE56_H

#include "stages/object_models.h"
#include "stages/draw56.h"
#include "stages/placements.h"
#include "sound/playback.h"

/* the cell rows of placements that each get a task. Bantam Street's group
 * 4 rows take their models from its group 3 tables */
extern TaskPlacement *stage5_group4_cells[STAGE5_CELL_COUNT];
extern TaskPlacement *stage6_group3_cells[STAGE6_CELL_COUNT];

/* a Bantam Street model ID selects a placement's motion, its factory and
 * its impact sound */
enum BantamProp {
    BANTAM_BARRIER = 1,
    BANTAM_GATE = 5,
    BANTAM_SWING_A = 12,
    BANTAM_SWING_B = 13,
    BANTAM_AREA = 16
};

enum GrindSquareProp {
    GRIND_SQUARE_PLATFORM = 10,
    GRIND_SQUARE_SIMPLE_UV = 19,
    GRIND_SQUARE_UV_WITH_MOTION_FLAG = 25
};

enum { STAGE_SPECIAL, STAGE_LINKED, STAGE_PARENT };

/* the kind of group 4 placement each Bantam Street model ID makes. an ID
 * with a motion is STAGE_SPECIAL. BANTAM_AREA is STAGE_PARENT, and its
 * placement makes an area task. any other ID is STAGE_LINKED, and its
 * placement links to an area task whose volume holds it */
extern int stage5_object_types[20];

/* set the motion or UV animation each Bantam Street group 4 and Grind
 * Square group 3 placement takes. init_stage5_objects also sets
 * stage5_object_types. call them before the first cell spawns */
void init_stage5_objects(Task *task);
void init_stage6_objects(Task *task);
void spawn_stage5_group4(Task *task, int cell);
void spawn_stage6_group3(Task *task, int cell);
void clear_stage5_group4(Task *task, int cell);
void clear_stage6_group3(Task *task, int cell);
void init_stage5_object_state(void);
void init_stage6_object_state(void);
void clear_stage5_object_state(void);
void clear_stage6_object_state(void);
Task *create_scaled_bounce(Task *parent, TaskPlacement *placement, int sound);

void delete_stage5_npc_group(Task *, int);

/* a clear_ function forgets its placements' tasks without deleting them */
void clear_stage5_group6(Task *, int);
void clear_stage6_group5(Task *, int);
void clear_stage5_objects(Task *);
void clear_stage6_objects(Task *);
void change_stage5_objects(Task *, int, int);
void change_stage6_objects(Task *, int, int);
void draw_stage5_cells(Task *);
void draw_stage6_cells(Task *);
void draw_all_stage6_cells(Task *);

#endif
