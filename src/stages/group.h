#ifndef JGR_STAGE_GROUP_H
#define JGR_STAGE_GROUP_H

#include "stages/view.h"
#include "draw/ninja_state.h"
#include "task/queue.h"
#include "draw/matrix.h"
#include "stages/spawn_event.h"
#include "task/pool.h"
#include "stages/placements.h"
#include "stages/stage_cells.h"

enum { GROUP_COUNT = 7, GROUP_EFFECT_COUNT = 10 };
/* what a StageUpdate returns to keep its group running */
#define STAGE_RUNNING (-1)
typedef int (*StageUpdate)(Task *);

/* each table holds a district's callback at index StageGroupTask.group, in
 * the order DECLARE_GROUP lists the districts below. a null entry is
 * skipped */
extern TaskCallback stage_group_init[GROUP_COUNT];
extern TaskCallback stage_group_destroy[GROUP_COUNT];
extern TaskCallback stage_group_start[GROUP_COUNT];
extern TaskCallback stage_group_finish[GROUP_COUNT];
extern StageUpdate stage_group_update[GROUP_COUNT];
extern TaskCallback stage_group_draw[GROUP_COUNT];
extern CommandCallback stage_group_init_child[GROUP_COUNT];
extern CommandCallback stage_group_destroy_child[GROUP_COUNT];
extern CommandCallback stage_group_draw_child[GROUP_COUNT];

/* group indexes the tables above. on its first tick, update_stage_group
 * runs the group's start and then its update. each later tick runs the
 * update alone. an update result of 0 or more makes the next tick run its
 * finish and delete the task. nothing runs while queue_busy is set */
void init_stage_group(Task *task, int group);
void destroy_stage_group(Task *task);
void update_stage_group(Task *task);
void draw_stage_group(Task *task);
void delete_stage_group(void);
void delete_stage_effects(void);
void set_play_step_unless_ending(int step);

#define DECLARE_GROUP(district)                                                \
    int district##_cell_area(int cell);                                        \
    void init_##district##_stage(Task *task);                                  \
    void destroy_##district##_stage(Task *task);                               \
    void start_##district##_stage(Task *task);                                 \
    void finish_##district##_stage(Task *task);                                \
    int update_##district##_stage(Task *task);                                 \
    void draw_##district##_stage(Task *task);                                  \
    void draw_child_##district##_stage(Command *cmd)

DECLARE_GROUP(shibuya);
DECLARE_GROUP(kogane);
DECLARE_GROUP(benten);
DECLARE_GROUP(final);
DECLARE_GROUP(bantam);
DECLARE_GROUP(grind_square);
DECLARE_GROUP(extra);

#undef DECLARE_GROUP

typedef struct {
    Task task;
    int step, group;
    /* the reserved arrays place cell_hits at byte 0x274 of the SH-4's task,
     * and effects at byte 0x6c0. each starts where the field before it
     * ends, at byte 0x74 or 0x43c. nothing reads them */
    unsigned char reserved_before_hits[0x274 - 0x74];
    /* cell_hits[cell] holds the hits on that cell's collision. no stage has
     * more cells than STAGE2_CELL_COUNT */
    struct Hit *cell_hits[STAGE2_CELL_COUNT];
    unsigned char reserved_after_hits[0x6c0 - 0x43c];
    struct SoundEffect *effects[GROUP_EFFECT_COUNT];
    void **npc_groups;
    StageObjectPlacement ***cell_objects;
    int reserved;
    void *buffer;
    int unused_status;
    unsigned stage1_cell_flags;
    int reserved_tail;
} StageGroupTask;

typedef struct {
    Command command;
    Task *parent;
    int reserved, group;
} StageGroupChild;

/* 1 when cell is target or lists target in stage_visibility, else 0. a
 * negative cell sees nothing. any other cell must index stage_visibility */
int cell_sees(int cell, int target);
/* copy plane into the contact list. past 20 planes since
 * reset_plane_contacts, the call never returns */
void register_stage_plane(StagePlane *plane);
void reset_stage_cells(void);
void update_stage_cells(void);
void disable_stage_visibility(void);
void draw_centered_backdrop(void);
void draw_stage_backdrop(void);
void disable_cell_light(void);
void disable_cell_colors(void);
void step_cell_lighting(void);
void apply_cell_lighting(void);
void clear_effect_map(void);
/* init_stage_events binds the current stage record's trigger lists and runs
 * the list stage_events returns. callback spawns the models the commands ask
 * for. delete_stage_triggers deletes the tasks the lists' records hold.
 * clear_stage_triggers only forgets them */
void init_stage_events(Task *task, StageSpawnCallback callback);
void delete_stage_triggers(Task *task);
void clear_stage_triggers(Task *task);
void update_stage_triggers(Task *task);
void stop_stage_targets(Task *task);
/* forget the target areas without deleting their tasks, and leave
 * target_status for init_stage_targets to clear */
void clear_stage_targets(Task *task);
/* on one tick in four, phase 0 of the four, update each target area's
 * counts. the first such tick that finds every area complete calls the
 * callback init_stage_targets took. on a phase 0 tick, update_stage_targets
 * returns TARGETS_PENDING until then, and TARGETS_COMPLETE from then on. on
 * any other tick it returns the phase, 1, 2 or 3. no caller reads the
 * result */
int update_stage_targets(Task *task);

#endif
