#ifndef JGR_AREA_WAVE_H
#define JGR_AREA_WAVE_H

#include "object/area_events.h"
#include "object/area_slots.h"
#include "stages/stage_parents.h"

/* the TASK_ENEMY_PARENT task. slots[area] is the task that parents the
 * area's waves, or null */
typedef struct {
    Task task;
    Task *slots[AREA_COUNT];
} EnemyParent;

/* the groups table init_area_objects took */
extern EnemySpawn ****area_groups;

#endif
