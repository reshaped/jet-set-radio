#ifndef JGR_STAGE2_SPAWN_H
#define JGR_STAGE2_SPAWN_H

#include "stages/kogane/cells.h"

/* group 3 placement indexes. KOGANE_SLOW_SWING and KOGANE_FULL_SPEED_SWING
 * both play stage2_motion_5. the slow one plays it at half speed */
enum KoganeProp {
    KOGANE_ONE_WAY = 0,
    KOGANE_TILT = 1,
    KOGANE_HIT = 4,
    KOGANE_MIRROR = 5,
    KOGANE_IMPACT = 7,
    KOGANE_EMITTER = 8,
    KOGANE_GROUP_ONE_WAY = 9,
    KOGANE_SLOW_SWING = 17,
    KOGANE_ONCE = 18,
    KOGANE_TEXTURE = 19,
    KOGANE_TRACK = 30,
    KOGANE_FULL_SPEED_SWING = 87
};

enum { STAGE2_OBJECT_COUNT = 91 };

/* a placement's role in spawn_stage2_group3. a STAGE2_PARENT placement
 * spawns an area. the area links each STAGE2_LINKED placement of its row
 * that lies inside it. a STAGE2_SINGLE placement takes no link */
enum { STAGE2_SINGLE, STAGE2_LINKED, STAGE2_PARENT };

/* a factory spawns a group 3 placement's task. it returns null when no task
 * ID in its range is free. the task keeps placement. its destructor clears
 * placement->task. each factory but create_stage2_emitter stores sound as its
 * prop's sound_id */
typedef Task *(*Stage2Factory)(Task *parent, Stage2Placement *placement,
                               int sound);

/* each table is indexed by a group 3 placement's index. stage2_factory_sounds
 * holds the sound its factory takes. stage2_object_types holds its role */
extern Stage2Factory stage2_factories[STAGE2_OBJECT_COUNT];
extern int stage2_factory_sounds[STAGE2_OBJECT_COUNT];
extern int stage2_object_types[STAGE2_OBJECT_COUNT];

/* fill the factory tables for each index a placement in stage2_group3_cells
 * holds. store in each placement's data the motion or track its prop plays.
 * an index given no factory becomes a STAGE2_PARENT. call it after
 * select_stage2_cells picks the split cells' rows, and before
 * spawn_stage2_group3 */
void init_stage2_factories(Task *task);

Task *create_knock_prop(Task *parent, Stage2Placement *placement, int sound);
Task *create_stage2_tilt(Task *parent, Stage2Placement *placement, int sound);
Task *create_stage2_mirror(Task *parent, Stage2Placement *placement, int sound);
Task *create_stage2_hit_prop(Task *parent, Stage2Placement *placement,
                             int sound);

Task *create_swing_prop(Task *parent, Stage2Placement *placement, int sound);
Task *create_one_way_prop(Task *parent, Stage2Placement *placement, int sound);
Task *create_one_way_group_prop(Task *parent, Stage2Placement *placement,
                                int sound);
Task *create_stage2_impact(Task *parent, Stage2Placement *placement, int sound);
Task *create_stage2_texture_prop(Task *parent, Stage2Placement *placement,
                                 int sound);
Task *create_light_prop(Task *parent, Stage2Placement *placement, int sound);

Task *create_stage2_track_prop(Task *parent, Stage2Placement *placement,
                               int sound);
Task *create_stage2_bounce(Task *parent, Stage2Placement *placement, int sound);
Task *create_once_prop(Task *parent, Stage2Placement *placement, int sound);

#endif
