#ifndef JGR_VOLUME_H
#define JGR_VOLUME_H

#include "motion/vector.h"
#include "collision/query.h"

enum { VOLUME_FACES = 6 };
/* faces[i] is a point on face i's plane, and faces[VOLUME_FACES + i] is that
 * plane's outward normal */
typedef struct {
    Vec3 faces[2 * VOLUME_FACES];
} ConvexVolume;

/* a step of a skater's trigger, from the mission set's player_events. type is
 * one of player_triggers.c's TRIGGER_ values, the move the step asks for. a
 * move counts only inside one of the step's volumes. there a distance step
 * sums player->speed over its updates, and completes when the sum reaches
 * distance. a time step completes when player->trigger_time reaches time.
 * nothing adds to trigger_time. the skater fails the trigger inside one of
 * the step's fail volumes */
typedef struct TriggerStep {
    int type;
    float distance, time;
    ConvexVolume *volumes;
    unsigned volume_count;
    ConvexVolume *fail_volumes;
    unsigned fail_volume_count;
} TriggerStep;

/* these return 1 where point lies in volume or in bounds, or on its surface,
 * else 0 */
int in_volume(Vec3 *point, ConvexVolume *volume);
int in_bounds(Vec3 *point, Bounds *bounds);
/* in_step_volumes returns 1 where point lies in one of step's volumes, else
 * 0. in_fail_volumes tests step's fail volumes alike. both return 0 for a
 * null point or step */
int in_step_volumes(Vec3 *point, TriggerStep *step);
int in_fail_volumes(Vec3 *point, TriggerStep *step);

#endif
