#ifndef JGR_MOTION_ENEMY_REACTION_H
#define JGR_MOTION_ENEMY_REACTION_H

#include "collision/bodies.h"

struct TargetState;

/* the knockback a contact gives hit's own part, as a displacement on x and z.
 * it is the part's last step plus a push away from the other part, scaled
 * down. the push's length is a weighted mean of the two parts' speeds, with
 * own_weight on the own part's. parts that share x and z get the step back to
 * where the own part was, y included */
Vec3 enemy_hit_response(PairHit *hit, float own_weight);
/* the speeds a skater's hit slides Onishima or a squad member at, 10 and 20
 * km/h. a skater faster than the enemy by HARD_SLIDE_SPEED or more slides it
 * at that speed, and any slower hit slides it at LIGHT_SLIDE_SPEED */
#define LIGHT_SLIDE_SPEED (0.92592597F * MOTION_STEP)
#define HARD_SLIDE_SPEED (1.8518519F * MOTION_STEP)
/* set *yaw to the heading from position to target's center. a null target
 * leaves *yaw as it was */
/* @bug the original gives *yaw an unset value where position and target's
 * center lie under 0.1 apart in x and z. the port sets it to 0 there */
void face_effect_target(struct TargetState *target, int *yaw, Vec3 *position);

#endif
