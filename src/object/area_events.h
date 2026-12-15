#ifndef JGR_AREA_EVENTS_H
#define JGR_AREA_EVENTS_H

#include "timing.h"
#include "task/task.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_tracking.h"

/* an event's type, which says what its value and data hold. a message event
 * shows data.text and plays voice track value. it does so only when the
 * game's language is the event's */
enum AreaEventType {
    AREA_WAVE = 1, /* value: the wave. data.task: its task, once started */
    /* value: a wave event's index in the script. the wave's groups stop */
    AREA_STOP = 2,
    /* value: a wave event's index in the script. the wave's task is deleted,
     * and its groups with it */
    AREA_DELETE = 4,
    AREA_MESSAGE = 8, /* the same as AREA_MESSAGE_JP */
    AREA_COMMAND = 16, /* value: the enemy type whose banks to request */
    AREA_MESSAGE_JP = 32,
    AREA_MESSAGE_EN = 64,
    AREA_MESSAGE_DE = 128,
    AREA_MESSAGE_FR = 256,
    AREA_MESSAGE_ES = 512,
    AREA_MESSAGE_IT = 1024
};

/* one event of an area's script. a script lists its events in order of
 * second, and ends at the first whose second is negative */
typedef struct {
    int second; /* on the area's clock */
    unsigned type; /* an AreaEventType */
    int value;
    union {
        Task *task;
        const char *text;
    } data;
} AreaEvent;

typedef void (*AreaEventCallback)(AreaEvent *, int);

/* the tick of an area's clock at which second s falls. both arms compute
 * s * GAME_TICKS_PER_SECOND. outside PAL50, where that is 30, the product is
 * spelled as shifts */
#ifdef JGR_PAL50
#define AREA_EVENT_TICK(s) ((s) * GAME_TICKS_PER_SECOND)
#else
#define AREA_EVENT_TICK(s) ((((s) << 4) - (s)) << 1)
#endif

/* the tables init_area_objects takes. mission_enemy_regions and
 * mission_enemy_groups read the current mission set, and stage_area_scripts
 * the stage record */
EnemyRegions ***mission_enemy_regions(void);
EnemySpawn ****mission_enemy_groups(void);
AreaEvent **stage_area_scripts(void);

/* set the function that runs an event, which it passes the event's area */
void set_area_event_callback(AreaEventCallback callback);
/* make events the active script, timed by area's clock,
 * stage_area_elapsed[area]. the clock counts the ticks the stage timer runs
 * with the skater in the area */
void set_area_events(AreaEvent *events, int area);
AreaEvent *get_area_events(void);
/* the last wave event of events whose second has come on area's clock, or
 * null. events may be null */
AreaEvent *current_area_wave(AreaEvent *events, int area);
/* forget the task of each wave event in events, which may be null */
void clear_area_waves(AreaEvent *events);
/* the active script's first event whose second falls on its clock's present
 * tick, or null. find_area_event returns null while the stage timer is
 * stopped or the skater is outside the script's area */
AreaEvent *find_area_event(void);
/* run the callback on each other event of the active script whose second
 * is active's. active is the event find_area_event returned, which the
 * caller has run. the call does nothing for a null active. it also does
 * nothing while the stage timer is stopped or the skater is outside the
 * script's area */
void dispatch_area_events(AreaEvent *active);

/* take tables indexed by area, which must outlive the area objects. each
 * table is null or holds AREA_COUNT entries. regions[area] lists the area's
 * region maps up to a null one. groups[area][wave] lists the spawn lists of
 * a wave's groups up to a null one. scripts[area] is the area's script, or
 * null.
 *
 * the call makes area_event the function that runs each event. unless
 * scripts is null, area's script becomes the active one. enemy_regions
 * becomes area's first region map. where area has none, it becomes the
 * first map of the last area with one, or null */
void init_area_objects(Task *parent, EnemyRegions ***regions,
                       EnemySpawn ****groups, AreaEvent **scripts, int area);

/* stop_object_area for every area */
void stop_area_objects(Task *parent);
/* forget the wave tasks of every area's script, deleting none */
void clear_area_objects(Task *parent);
/* on every fourth call, look for a region that holds position among the
 * current area's region maps. set enemy_regions to the first map with one,
 * and keep the map when none has one */
void update_area_objects(Task *parent, Vec3 *position);
/* delete area's wave slot and its waves with it, then forget the wave tasks
 * of area's script */
void stop_object_area(Task *parent, unsigned area);
/* make area's script the active one, and start its last wave already due.
 * the area's clock goes back to that wave's second. the call does nothing
 * if area has a wave slot, or if init_area_objects took null scripts.
 * without the TASK_ENEMY_PARENT task it does nothing either */
void start_object_area(Task *parent, unsigned area);

/* run one event of area's script, by its type */
void area_event(AreaEvent *event, int area);
/* start a wave event's wave, unless the event holds its task already. the
 * wave is a task under area's wave slot, which the call makes if area has
 * none. it has an enemy group for each of the wave's spawn lists. parent
 * goes unread. without the TASK_ENEMY_PARENT task the call does nothing */
void start_enemy_wave(Task *parent, AreaEvent *event, int area);
/* delete the task of the wave event at index event->value of the active
 * script. the wave's groups go with it, and the event forgets the task.
 * without the TASK_ENEMY_PARENT task the call does nothing */
void remove_enemy_wave(AreaEvent *event);
/* stop the groups of the wave event at index event->value of the active
 * script. the event forgets its task, which isn't deleted. without the
 * TASK_ENEMY_PARENT task the call does nothing */
void stop_enemy_wave(AreaEvent *event);
/* create a group under parent for each spawn list of area's wave */
void spawn_enemy_wave(Task *parent, int area, int wave);

/* hooks that area_event, init_area_objects and area_change_below_passage call.
 * only area_command acts: it requests the banks of enemy type value */
void area_begin(Task *task, int area);
void area_wave_started(Task *task, int area);
void area_wave_stopped(Task *task, int area);
void area_wave_deleted(Task *task, int area);
void area_command(Task *task, unsigned value);
void area_change(Task *task, int area);
/* the callbacks of a wave slot's task and of each wave's */
void enemy_wave_slot_init(Task *task);
void enemy_wave_slot_destroy(Task *task);
void enemy_wave_slot_update(Task *task);

/* the active script and the area whose clock times it. the callback runs
 * each of the script's events with that area */
extern AreaEvent *area_events;
extern int area_events_area;
extern AreaEventCallback area_event_callback;

/* call area_change for an area from 0 to PASSAGE - 1, and do nothing for
 * any other, a negative one included */
void area_change_below_passage(Task *parent, int area);

#endif
