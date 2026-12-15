#ifndef JGR_STAGE_EVENTS_H
#define JGR_STAGE_EVENTS_H

#include "stages/spawn_event.h"

typedef struct StageEvent StageEvent;

enum StageEventType {
    EVENT_END = 0,
    EVENT_SIGNAL_ENEMY = 1,
    EVENT_SPAWN_ENEMY = 2,
    EVENT_SPAWN_LINKED_ENEMY = 3,
    EVENT_DELETE_ENEMY = 4,
    EVENT_STOP_ENEMY = 5,
    EVENT_SET_SLOT = 6,
    EVENT_DELETE_SLOT = 7,
    EVENT_UNUSED_SLOT = 8,
    EVENT_SPAWN_MODEL = 9,
    EVENT_DELETE_MODEL = 10,
    EVENT_ACTIVATE_MODEL = 11,
    EVENT_START_SEQUENCE = 12,
    EVENT_DELETE_SEQUENCE = 13,
    EVENT_START_CAMERA = 14,
    EVENT_START_REPLAY = 15,
    EVENT_SHOW_MESSAGE = 16,
    EVENT_STAGE_CLEAR = 17,
    EVENT_STAGE_FAILURE = 18,
    EVENT_DELETE_ENEMIES = 19,
    EVENT_SET_RECORD = 20,
    EVENT_SET_MISSION = 21,
    EVENT_RESTART_STAGE = 22,
    EVENT_SHOW_ATTRACT_MARKER = 23,
    EVENT_DELETE_ATTRACT_MARKER = 24,
    EVENT_ADVANCE_ATTRACT = 25,
    EVENT_LOAD_ATTRACT = 26,
    EVENT_SET_CROSSING_MASK = 27,
    EVENT_PRELOAD_CAMERA = 28,
    EVENT_SHOW_ROUTE_MARKER = 29,
    EVENT_DELETE_ROUTE_MARKER = 30,
    EVENT_SHOW_SELECTION = 31,
    EVENT_HIDE_SELECTION = 32,
    EVENT_SELECTION_EFFECT = 33,
    EVENT_SET_NEXT_RECORD = 34,
    EVENT_SET_NEXT_MISSION = 35,
    EVENT_DELETE_MODELS = 36,
    EVENT_SET_ENEMY_TRIGGERS = 38,
    EVENT_START_RANDOM_MOTION = 39,
    EVENT_STOP_RANDOM_MOTION = 40,
    EVENT_START_STAGE5_MOTION = 41,
    EVENT_START_TRAINING = 42,
    EVENT_STOP_TRAINING = 43,
    EVENT_SET_COMMAND_FLAG = 44,
    EVENT_CLEAR_COMMAND_FLAG = 45
};

typedef union {
    StageEvent *target;
    struct {
        int id;
        Task *task;
    } enemy;
    struct {
        int id, target_id;
        struct TargetState *target;
        int counts_for_goal, spray_started, completed;
        Task *task;
    } linked_enemy;
    StageSpawn spawn;
    struct {
        int slot, recording, status;
        Task *task;
    } sequence;
    struct {
        int id;
        const char *text;
        int language;
    } message;
    int values[7];
} StageEventData;

/* a list of events ends at one of type EVENT_END */
struct StageEvent {
    unsigned type;
    StageEventData data;
};

/* nonzero from an EVENT_SET_COMMAND_FLAG until an EVENT_CLEAR_COMMAND_FLAG */
int get_stage_command_flag(void);
StageEvent *stage_events(void);
StageEvent **stage_event_lists(void);
/* spawn_event_model hands its event's spawn record to callback, and does
 * nothing without one */
void set_spawn_callback(StageSpawnCallback callback);
void spawn_event_model(Task *parent, StageEvent *event);
/* event->data.target is the EVENT_SPAWN_MODEL event whose child the next two
 * delete or activate. delete_event_models deletes the child of every such
 * event in stage_event_lists */
void delete_event_model(Task *parent, StageEvent *event);
void activate_event_model(Task *parent, StageEvent *event);
void delete_event_models(Task *parent, StageEvent *event);

/* each walks event up to its EVENT_END. delete_stage_events deletes the
 * tasks the events started, and clear_stage_events forgets them */
void delete_stage_events(StageEvent *event);
void clear_stage_events(StageEvent *event);
void spawn_stage_events(Task *parent, StageEvent *event);
void dispatch_stage_event_list(Task *parent, StageEvent *event);
void reset_stage_event_lists(Task *parent);
void delete_stage_event_lists(Task *parent);
void clear_stage_event_lists(Task *parent);
void update_stage_event_lists(Task *parent);
void set_target_event_lists(Task *parent, StageEvent **events);
void delete_target_event_lists(Task *parent);
void clear_target_event_lists(Task *parent);
void update_event_target_counts(Task *parent);
void show_stage_message(Task *parent, StageEvent *event);

/* update_stage_event_lists runs the first list once the skater's trigger
 * result is TRIGGER_SUCCESS. it runs the second once the result is
 * TRIGGER_FAILURE */
StageEvent *stage_first_event_list(void);
StageEvent *stage_second_event_list(void);

/* the completed targets in target_event_lists, as update_event_target_counts
 * last counted them. goal_completed_event_targets leaves out those that don't
 * count toward the goal */
extern int goal_completed_event_targets, all_completed_event_targets;

/* lists whose linked enemies and sequences count as targets, up to a null
 * list */
extern StageEvent **target_event_lists;

/* the skater writes its trigger result, TRIGGER_SUCCESS or TRIGGER_FAILURE,
 * through the first. the playback sets the second at its end */
int *stage_trigger_result_address(void);
int *stage_playback_complete_address(void);
void delete_stage_task(void);
int event_target_total(void);
int event_target_active(StageEvent *);

/* delete the play task, and have the stage task load next_record and
 * next_mission. without a play task it does nothing */
void restart_stage(void);

#endif
