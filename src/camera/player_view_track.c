#include "timing.h"
#include "motion/angles.h"
#include "camera/view_commands.h"
#include "collision/contact.h"

#pragma opt_common_subs off

enum { SIGHT_CLEAR, SIGHT_BLOCKED };
#define VIEW_WALL_MARGIN 4
#define VIEW_NEAR_WALL 10
#define VIEW_LIFT_STEP 2
#define VIEW_MAX_LIFT 30
#define VIEW_FOLLOW_WEIGHT 0.3F
#define VIEW_SPRAY_DISTANCE 30

/* a hit sets effect_timer to VIEW_SHAKE_SECONDS of ticks. as it runs down,
 * the aim swings VIEW_SHAKE_HEIGHT up and down through one sine wave */
#define VIEW_SHAKE_SECONDS 0.3F
#define VIEW_SHAKE_HEIGHT 5

static inline void choose_view(PlayerView *view, Player *player)
{
    move_player_view(view, player);
    switch (player->view_action) {
    case PLAYER_VIEW_CHASE:
        chase_player_view(view, player);
        break;
    case PLAYER_VIEW_WALL:
        follow_player_wall(view, player);
        break;
    case PLAYER_VIEW_GRIND:
        follow_player_grind(view, player);
        break;
    case PLAYER_VIEW_LOW:
        follow_player_low(view, player);
        break;
    case PLAYER_VIEW_HIGH:
        follow_player_high(view, player);
        break;
    }
}

/* put the eye VIEW_WALL_MARGIN off the wall at hit, aimed at the skater. a
 * hit within VIEW_NEAR_WALL of upper_position, measured horizontally, calls
 * for the overhead view, and any other drops it */
static inline void avoid_obstruction(PlayerView *view, Player *player,
                                     SegmentHit *hit)
{
    if (horizontal_distance(&player->upper_position, &hit->point) <
        VIEW_NEAR_WALL) {
        update_view_probe(view, player);
    } else {
        view->probe_active = 0;
    }
    view->position = hit->point;
    view->position.x += hit->plane.normal.x * VIEW_WALL_MARGIN;
    view->position.y += hit->plane.normal.y * VIEW_WALL_MARGIN;
    view->position.z += hit->plane.normal.z * VIEW_WALL_MARGIN;
    view->target = player->upper_position;
}

void track_player_view(PlayerView *view, Player *player)
{
    Vec3 direction;
    SegmentHit *hit;

    if (player->recenter_view || view->mode == VIEW_MODE_RESPAWN ||
        view->mode == VIEW_MODE_EFFECT) {
        align_player_view(view, player);
        view->mode = VIEW_MODE_ALIGNED;
    }
    if (view->mode == VIEW_MODE_TRACK) {
        float y = player->position.y;
        float height = player->wall_height;
        /* height_offset raises the chase eye. in this mode it moves only while
         * the skater's y is wall_height. it moves VIEW_LIFT_STEP a tick, which
         * MOTION_STEP doesn't scale. it climbs to VIEW_MAX_LIFT while the
         * ground probe hits nothing and raise_camera_on_drop is set. otherwise
         * it sinks back to 0 */
        if (y == height) {
            if (!view->ground_hits && player->raise_camera_on_drop) {
                view->height_offset += VIEW_LIFT_STEP;
                if (view->height_offset > VIEW_MAX_LIFT) {
                    view->height_offset = VIEW_MAX_LIFT;
                }
            } else if (height > y) {
                /* @bug this test is never true, since y equals height here */
                view->height_offset += VIEW_LIFT_STEP;
                if (view->height_offset > VIEW_MAX_LIFT) {
                    view->height_offset = VIEW_MAX_LIFT;
                }
            } else {
                view->height_offset -= VIEW_LIFT_STEP;
                if (view->height_offset < 0) {
                    view->height_offset = 0;
                }
            }
        }

        approach_view_point(&view->target, &view->desired_target,
                            VIEW_FOLLOW_WEIGHT);
        approach_view_point(&view->position, &view->desired_position,
                            VIEW_FOLLOW_WEIGHT);
        /* in SIGHT_CLEAR, the eye goes to a sight hit's wall once path_hits
         * and sight_hits both hold a hit. in SIGHT_BLOCKED, it follows the
         * sight hits until sight_hits is empty. any mode but VIEW_MODE_TRACK
         * leaves the view SIGHT_BLOCKED */
        switch (view->obstructed) {
        case SIGHT_CLEAR:
            if (view->path_hits && view->sight_hits) {
                hit = view->sight_hits->data;
                if (hit) {
                    avoid_obstruction(view, player, hit);
                    view->obstructed = SIGHT_BLOCKED;
                }
            } else {
                view->probe_active = 0;
            }
            break;
        case SIGHT_BLOCKED:
            if (view->sight_hits) {
                hit = view->sight_hits->data;
                if (hit) {
                    avoid_obstruction(view, player, hit);
                }
            } else {
                view->obstructed = SIGHT_CLEAR;
                view->probe_active = 0;
            }
            break;
        }
        choose_view(view, player);
        probe_player_view(view, player);
        probe_view_ground(view, player);
    } else {
        view->height_offset = 0;
        view->distance =
            horizontal_distance(&view->desired_position, &view->desired_target);
        choose_view(view, player);
        switch (view->mode) {
        case VIEW_MODE_EFFECT:
        case VIEW_MODE_ALIGNED:
            view->position = view->desired_position;
            view->target = view->desired_target;
            break;
        }
        probe_player_view(view, player);
        probe_view_ground(view, player);
        view->probe_active = 0;
        view->obstructed = SIGHT_BLOCKED;
    }

    /* while the skater sprays a group target, the eye stands
     * VIEW_SPRAY_DISTANCE along the target's normal from the skater. it aims
     * halfway between the skater and the target's center */
    if (player->spraying && player->group_spray) {
        float x = player->upper_position.x +
                  player->target_normal.x * VIEW_SPRAY_DISTANCE;
        float y = player->upper_position.y +
                  player->target_normal.y * VIEW_SPRAY_DISTANCE;
        float z = player->upper_position.z +
                  player->target_normal.z * VIEW_SPRAY_DISTANCE;
        float target_x, target_y, target_z;

        view->main.position.x = x;
        view->main.position.y = y;
        view->main.position.z = z;
        target_x = (player->upper_position.x + player->target_center.x) * 0.5F;
        target_y = (player->upper_position.y + player->target_center.y) * 0.5F;
        target_z = (player->upper_position.z + player->target_center.z) * 0.5F;
        direction.x = target_x - x;
        direction.y = target_y - y;
        direction.z = target_z - z;
        njUnitVector(&direction);
        view->main.angle = ANGLE_QUARTER_TURN;
    } else {
        view->main.position.x = view->position.x;
        view->main.position.y = view->position.y;
        view->main.position.z = view->position.z;
        direction.x = view->target.x - view->position.x;
        /* @bug in PAL50 effect_timer counts down from 7.5 and stops at -0.5,
         * not 0. the aim then stays about 2 units low after a hit */
        direction.y = view->target.y +
                      njSin(player->effect_timer * (int)ANGLE_FULL_TURN /
                            (GAME_TICKS_PER_SECOND * VIEW_SHAKE_SECONDS)) *
                          VIEW_SHAKE_HEIGHT -
                      view->position.y;
        direction.z = view->target.z - view->position.z;
        njUnitVector(&direction);
        view->main.angle = view->fov;
    }
    view->main.direction.x = direction.x;
    view->main.direction.y = direction.y;
    view->main.direction.z = direction.z;
    view->main.roll = view->roll;
    view->mode = VIEW_MODE_TRACK;
    view->distance =
        horizontal_distance(&view->desired_position, &view->desired_target);
}
