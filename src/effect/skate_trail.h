#ifndef JGR_SKATE_TRAIL_H
#define JGR_SKATE_TRAIL_H

#include "effect/effect_motion.h"

/* a skate's trail, a model stretched between start and Player.points[point]. it
 * shows while active is set and remaining isn't 0. it shows only on a tick the
 * skater moves more than 0.5. in water such a tick leaves a MovingWake instead.
 * when the trail stops showing, a fading copy takes its last pose for half a
 * second */
typedef struct {
    Task task;
    /* side is the skate, 0 or 1 */
    int side, point, visible;
    /* start is where Player.points[point] stood as the trail began, moved by
     * position_delta each tick the trail shows. previous_player and previous
     * hold Player.position and position as of the last tick */
    Vec3 position, start, previous_player, previous;
    int yaw, pitch;
    float scale;
    /* ticks left to show, or -1 for no limit. a motion with
     * PLAYER_MOTION_SHORT_TRAIL as the trail begins limits it to a fifth of a
     * second */
    int remaining;
    /* set while the motion has PLAYER_MOTION_TRAIL_A for skate 0, or
     * PLAYER_MOTION_TRAIL_B for skate 1 */
    int active;
    Model *model;
    Motion *motion;
    float frame;
} SkateTrail;

void update_skate_trail(Task *);
void draw_skate_trail(Task *);
void init_skate_trail(Task *, void *);

#endif
