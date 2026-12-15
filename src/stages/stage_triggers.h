#ifndef JGR_STAGE_TRIGGERS_H
#define JGR_STAGE_TRIGGERS_H

#include "stages/stage_events.h"

enum TargetSource { TARGET_LIST_END, TARGET_IN_AREA, TARGET_FROM_EVENT };

/* an entry fires as its target starts being painted. kind TARGET_IN_AREA
 * watches the area's target index, and TARGET_FROM_EVENT watches source's
 * target. a list ends at kind TARGET_LIST_END */
typedef struct {
    int kind, index, area;
    StageEvent *source;
    int active;
    StageEvent *events;
} TargetEvent;

typedef struct {
    int threshold;
    /* areas 0 to 4 count that area's completed required targets. area 6
     * counts the stage's, event targets included. area 5, or any past 6,
     * never fires */
    unsigned area;
    StageEvent *events;
} AreaThreshold;

typedef struct {
    int points;
    StageEvent *events;
} TrickEvent;

/* ResultEvent, SelectionEvent and EnemyFlagEvent lists end at a null
 * source */
typedef struct {
    StageEvent *source;
    int fired, unused_status;
    StageEvent *events;
} ResultEvent;

typedef struct {
    StageEvent *source; /* an EVENT_SHOW_SELECTION event */
    int fired;
    StageEvent *events;
} SelectionEvent;

typedef struct {
    StageEvent *source;
    int argument, fired;
    StageEvent *events;
} EnemyFlagEvent;

/* init_message_events and clear_message_events do nothing */
void init_message_events(Task *);
void clear_message_events(Task *);

/* each set function keeps its list. the delete and clear functions pass
 * each entry's events to delete_stage_events and clear_stage_events. each
 * update function spawns an entry's events as its condition comes true */

/* set_target_events rearms every entry. update_target_events rearms an
 * entry once its target stops being painted, and passes over one without
 * events */
void set_target_events(Task *, TargetEvent *);
void delete_target_events(Task *);
void clear_target_events(Task *);
void update_target_events(Task *);

/* threshold lists end at a negative threshold. set_area_thresholds zeroes
 * the stage's count and each area's. update_area_thresholds fires an entry
 * when its count rises to threshold or past it */
void set_area_thresholds(Task *, AreaThreshold *);
void delete_area_thresholds(Task *);
void clear_area_thresholds(Task *);
void update_area_thresholds(Task *);

/* trick lists end at negative points. set_trick_events zeroes the trick
 * total. update_trick_events fires each entry whose points the total rises
 * to or past */
void set_trick_events(Task *, TrickEvent *);
void delete_trick_events(Task *);
void clear_trick_events(Task *);
void update_trick_events(Task *);

/* set_result_events rearms every entry. update_result_events fires an
 * entry once, when its EVENT_START_SEQUENCE source has a task and a status
 * of 1 */
void set_result_events(Task *parent, ResultEvent *events);
void delete_result_events(Task *parent);
void clear_result_events(Task *parent);
void update_result_events(Task *parent);

/* an entry's source is the EVENT_SPAWN_ENEMY or EVENT_SPAWN_LINKED_ENEMY
 * that spawns its group. set_enemy_flag_1_events rearms every entry.
 * update_enemy_flag_1_events fires the entry when the group sets
 * ENEMY_GROUP_TRIGGERED, and rearms it when the group is gone */
void set_enemy_flag_1_events(Task *parent, EnemyFlagEvent *events);
void delete_enemy_flag_1_events(Task *parent);
void clear_enemy_flag_1_events(Task *parent);
void update_enemy_flag_1_events(Task *parent);

/* the same, for ENEMY_GROUP_SIGNAL */
void set_enemy_flag_2_events(Task *parent, EnemyFlagEvent *events);
void delete_enemy_flag_2_events(Task *parent);
void clear_enemy_flag_2_events(Task *parent);
void update_enemy_flag_2_events(Task *parent);

/* set_selection_events rearms every entry and sets
 * selection_events_enabled. with a list, it also starts a route guide under
 * the TASK_SELECTION_EVENTS task. update_selection_events fires an entry
 * once, when its selection has shown and the route guide next reaches its
 * target */
void set_selection_events(Task *parent, SelectionEvent *events);
void delete_selection_events(Task *parent);
void clear_selection_events(Task *parent);
void update_selection_events(Task *parent);

/* the current stage record's trigger lists. they lie in the mission data,
 * and the update functions write to them */
TargetEvent *stage_target_events(void);
AreaThreshold *stage_area_thresholds(void);
ResultEvent *stage_result_events(void);
TrickEvent *stage_trick_events(void);
EnemyFlagEvent *stage_first_enemy_flags(void);
EnemyFlagEvent *stage_second_enemy_flags(void);
SelectionEvent *stage_selection_events(void);

/* showing a selection clears this. update_selection_events sets it
 * again while the route guide is away from its target. selection entries
 * fire only while it is set */
extern int selection_events_enabled;

#endif
