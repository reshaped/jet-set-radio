#ifndef JGR_STAGE_PLACEMENTS_H
#define JGR_STAGE_PLACEMENTS_H

#include "collision/model.h"
#include "stages/stage_cells.h"
#include "motion/uv.h"

enum PlacementFlags {
    PLACEMENT_COLLISION = 1,
    PLACEMENT_TRACK = 2,
    PLACEMENT_MOTION = 4,
    PLACEMENT_LINKED = 8,
    PLACEMENT_CELL_COLLISION = 0x20,
    PLACEMENT_UV = 0x40
};

#ifdef NONMATCHING
#define PLACEMENT_INDEX(index, table)                                          \
    ((unsigned)(index) < sizeof(table) / sizeof((table)[0]))
#define PLACEMENT_MODEL(table, index)                                          \
    (PLACEMENT_INDEX(index, table) ? (table)[index] : 0)
#else
#define PLACEMENT_INDEX(index, table) ((index) >= 0)
#define PLACEMENT_MODEL(table, index) ((table)[index])
#endif

enum SceneryState { SCENERY_INIT, SCENERY_ACTIVE, SCENERY_REMOVE };

typedef struct {
    int index;
    Vec3 position;
    Angles rotation;
    unsigned flags;
    CollisionGroup *collision;
    Task *task;
} Placement;

/* a placement without a scale. flags says what data holds.
 * PLACEMENT_MOTION marks a motion, PLACEMENT_TRACK a key track, and
 * PLACEMENT_LINKED the area task it lies in. task is the task made for the
 * placement, or null */
typedef struct {
    int index;
    Vec3 position;
    Angles rotation;
    unsigned flags;
    union {
        Motion *motion;
        KeyMotion *track;
        Task *linked;
    } data;
    Task *task;
} StageObjectPlacement;

/* a placement with a scale, as stages 3, 5 and 6 store them. flags says
 * what data holds, as in StageObjectPlacement. PLACEMENT_UV marks a UV
 * animation and PLACEMENT_COLLISION a collision group. a
 * GRIND_SQUARE_UV_WITH_MOTION_FLAG placement holds a UV animation under
 * PLACEMENT_MOTION */
typedef struct {
    int index;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    unsigned flags;
    union {
        Motion *motion;
        UvAnimation *scroll;
        CollisionGroup *collision;
        Task *linked;
    } data;
    Task *task;
} TaskPlacement;

typedef TaskPlacement Stage3Placement;

/* the caller stores the new task, or null, in placement->task. the task
 * keeps placement and clears placement->task when it is destroyed */
Task *create_stage5_barrier(Task *parent, TaskPlacement *placement);
Task *create_stage5_swing(Task *parent, TaskPlacement *placement);
Task *create_stage5_gate(Task *parent, TaskPlacement *placement);
Task *create_stage6_animated(Task *parent, TaskPlacement *placement);
Task *create_stage6_object(Task *parent, TaskPlacement *placement);
Task *create_lod_prop(Task *parent, TaskPlacement *placement);

/* the caller reserves id for create_flying_prop. each other factory here
 * reserves its own task ID */
Task *create_flying_prop(Task *parent, int id, Stage3Placement *placement);
Task *create_blinking_prop(Task *parent, Stage3Placement *placement);
Task *create_stage3_billboard(Task *parent, Stage3Placement *placement);
Task *create_stage3_loop_prop(Task *parent, Stage3Placement *placement);
Task *create_stage3_uv_prop(Task *parent, Stage3Placement *placement);
Task *create_proximity_prop(Task *parent, Stage3Placement *placement);
Task *create_contact_prop(Task *parent, Stage3Placement *placement);
Task *create_stage3_body_loop(Task *parent, Stage3Placement *placement);
Task *create_stage3_swing(Task *parent, Stage3Placement *placement);

/* while active, replacement stands in for original as cell's group 2
 * row. the collision groups the row holds are found through it, so free
 * them before original goes back */
typedef struct {
    int active, cell;
    TaskPlacement *replacement, *original;
} CellOverride;

extern Placement *stage5_group0_cells[STAGE5_CELL_COUNT];
extern Placement *stage5_group1_cells[STAGE5_CELL_COUNT];
extern TaskPlacement *stage5_group2_cells[STAGE5_CELL_COUNT];
extern Placement *stage5_group3_cells[STAGE5_CELL_COUNT];
/* a group G placement that switches to a lod model does so past
 * stageN_lod_distance_G from the camera. stageN_draw_distance_G is the
 * depth limit its draw culls nodes at */
extern float stage5_draw_distance_0, stage5_lod_distance_0;
extern float stage5_draw_distance_1, stage5_lod_distance_1;
extern float stage5_draw_distance_2, stage5_lod_distance_2;
/* a distance from the camera, not a depth limit: a group 4 placement past
 * it isn't drawn at all */
extern float stage5_draw_distance_4;

extern Placement *stage6_group0_cells[STAGE6_CELL_COUNT];
extern Placement *stage6_group1_cells[STAGE6_CELL_COUNT];
extern TaskPlacement *stage6_group2_cells[STAGE6_CELL_COUNT];
extern float stage6_draw_distance_0, stage6_lod_distance_0;
extern float stage6_draw_distance_2, stage6_lod_distance_2;
extern float stage6_lod_distance_3;

enum SceneryFlags {
    SCENERY_EASY = 2,
    SCENERY_SIMPLE = 4,
    SCENERY_ALWAYS_DRAW = 8
};

#endif
