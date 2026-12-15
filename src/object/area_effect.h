#ifndef JGR_AREA_EFFECT_H
#define JGR_AREA_EFFECT_H

#include "task/task.h"
#include "motion/vec3.h"
#include "object/area_slots.h"

/* y[area] is the height of the effects that start in that area */
typedef struct {
    float y[AREA_COUNT];
} AreaHeights;

extern AreaHeights area_effect_heights;
/* start an effect that plays once, at contact's x and z and the current
 * area's height. create_area_effect returns the effect's task, or null when
 * no task ID is free. contact is read only during the call */
Task *create_area_effect(Task *parent, Vec3 *contact);

#endif
