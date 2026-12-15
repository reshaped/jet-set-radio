#ifndef JGR_SPAWN_EVENT_H
#define JGR_SPAWN_EVENT_H

#include "task/task.h"

/* an EVENT_SPAWN_MODEL event's record. a district's spawn function looks
 * model up in its model tables, and motion in its motions */
typedef struct {
    void *arg; /* a SpawnPlayback value, cast to a pointer */
    int model, motion;
    unsigned phase; /* the starting frame, in ten-thousandths of the motion */
    unsigned speed; /* hundredths of a key per thirtieth of a second */
    int register_contact; /* nonzero adds the position as a target contact */
    /* the spawned task, which reads this record while it lives. the task
     * clears child only as its motion's end deletes it. whatever else
     * deletes the task must clear child */
    Task *child;
} StageSpawn;

typedef void (*StageSpawnCallback)(StageSpawn *);

/* a stage hands its district's spawn function to init_stage_events */
void spawn_stage1_model(StageSpawn *spawn);
void spawn_stage2_model(StageSpawn *spawn);
void spawn_stage3_model(StageSpawn *spawn);
void spawn_stage5_model(StageSpawn *spawn);
void spawn_stage6_model(StageSpawn *spawn);

/* set a waiting spawn playing, and leave any other as it is */
void activate_stage_spawn(Task *task);

#endif
