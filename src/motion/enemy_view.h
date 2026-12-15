#ifndef JGR_MOTION_ENEMY_VIEW_H
#define JGR_MOTION_ENEMY_VIEW_H

#include "collision/query.h"

/* the distance from the camera to position, or -1 where an enemy there is out
 * of view. out of view is farther than max_distance, behind the camera, or
 * outside the view cone. the cone is 1.1 times the field of view. within 100
 * units of the camera it widens, to 1.6 times at the camera. a position at the
 * camera gives 0 */
float enemy_view_distance(Vec3 *position, float max_distance);

/* it returns 1 where enemies may target the skater. it returns 0 when the
 * skater has no task, or while the skater tricks in the air, grinds or rides a
 * wall. it returns 0 too in the hit, knockdown, stage clear and finish
 * states */
int enemy_can_target_player(void);
/* it returns 1 for a hit tag that enemies' ground probes pass over, and 0
 * otherwise. the ground is the first hit without such a tag. some probes take
 * a hit with one as a wall */
int enemy_ignores_hit_tag(int tag);

enum EnemyDetail {
    ENEMY_CULLED,
    ENEMY_FULL_DETAIL,
    ENEMY_LOW_DETAIL,
    ENEMY_FADING
};

/* return how to draw an enemy, by the depth of its bounding sphere's center
 * through the current matrix, and set the render state for that draw. near,
 * start and end are rising depths. a depth under near is ENEMY_FULL_DETAIL, and
 * one from near to start ENEMY_LOW_DETAIL. from start the enemy is
 * ENEMY_FADING, and its alpha falls to nothing at end. a sphere that
 * sphere_depth_visible rejects at end is ENEMY_CULLED, and sets no state */
int set_enemy_detail_fade(BoundingSphere *sphere, float near, float start,
                          float end);
/* the same without ENEMY_LOW_DETAIL: full detail lasts until start */
int set_enemy_fade(BoundingSphere *sphere, float start, float end);

#endif
