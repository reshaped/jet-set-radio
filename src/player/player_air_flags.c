#include "timing.h"
#include "player/contact_tags.h"
#include "player/player_contact_motion.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "player/player.h"
#include "collision/contact.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))
/* a step-off keeps its tilt for STEP_OFF_TILT_TICKS. AIR_WALL shifts the
 * probe by WALL_PROBE_SHIFT, and AIR_GRIND_OFFSET by GRIND_PROBE_SHIFT, to
 * the side wall_side or grind_stance picks */
#define STEP_OFF_TILT_TICKS (3 * GAME_TICKS_PER_SECOND / 5)
#define WALL_PROBE_SHIFT 3
#define GRIND_PROBE_SHIFT 5

#pragma opt_common_subs off
#pragma opt_propagation off
void player_apply_state_flags(Player *player, unsigned flags)
{
    Vec3 velocity;
    Plane plane;
    Vec3 projection;
    int ticks, heading, normal, left, right, target, delta;
    HitStats *stats;
    float fraction;
    unsigned duration;
    int half, falling, grind_turn;
    float minimum, speed;

    player->view_action = PLAYER_VIEW_CHASE;
    player->air_trick_active = 0;
    player->jump_held = 0;
    player->air_timer = 0;
    player->has_edge = 0;
    player->slope_drag_active = 0;
    player->surface_jump = 0;
    player->air_peak_y = player->position.y;
    player->air_spin_active = 0;

    if (flags & AIR_SURFACE_JUMP) {
        int variant;

        player->view_action = PLAYER_VIEW_LOW;
        player->surface_jump = 1;
        njPushMatrixEx();
        rotate_x(player->angle_x);
        rotate_z(player->angle_z);
        rotate_y(player->angle);
        transform_player_offset(&velocity, 0, 0, -player->speed);
        njPopMatrixEx();

        player->vertical_speed = velocity.y;
        minimum = player->stats->min_surface_jump_speed;
        if (player->vertical_speed < minimum) {
            player->vertical_speed = minimum;
        }
        variant = random_surface_trick(player);
        player->motion = variant;
        ticks = (int)player_motion_ticks(
            player, player_action(player, variant)->motion);
        /* the rise lasts half the clip's ticks, rounded down. a clip of under 2
         * ticks divides by 0 */
        player->gravity = player->vertical_speed / (ticks >> 1);
        player->rise_gravity = player->gravity;

        /* projection is the horizontal velocity projected onto the ground
         * plane moved to the origin */
        plane = player->ground_plane;
        velocity.y = 0;
        plane.point.x = 0;
        plane.point.y = 0;
        plane.point.z = 0;
        njDistanceP2PL(&velocity, &plane, &projection);
        heading = game_angle(-velocity.x, -velocity.z);
        normal = game_angle(-plane.normal.x, -plane.normal.z);
        left = signed_angle(normal + ANGLE_QUARTER_TURN);
        right = signed_angle(normal - ANGLE_QUARTER_TURN);
        if (ABS(angle_delta(heading, left)) < ANGLE_QUARTER_TURN) {
            player->wall_heading = left;
        } else {
            player->wall_heading = right;
        }

        player->speed = game_sqrt(projection.x * projection.x +
                                  projection.z * projection.z);
        target = signed_angle(player->surface_heading + ANGLE_HALF_TURN);
        delta = angle_delta(target, player->angle);
        player->surface_jump_turn[0] = target - delta / 2;
        player->surface_jump_turn[1] = (int)((float)ABS(delta * 2) / ticks);
        player->air_tilt = 0;
        player->air_trick_active = 1;
        play_player_voice_0_or_1(player);
        player->air_motion_phase = AIR_RISING;
        player->training_move = TRAINING_SURFACE_JUMP;
    }

    if (flags & AIR_JUMP) {
        if (player->speed > SPEED_KMH(20)) {
            player->training_move = TRAINING_FAST_JUMP;
        } else {
            player->training_move = TRAINING_JUMP;
        }
        if (ABS(player->speed) > player->stats->trail_speed &&
            (flags & AIR_TRICK) &&
            !has_contact_tag(player->primary_tag, hit_tags_10_9)) {
            if (player_quick_turn(player)) {
                player->air_motion = random_double_air(player);
                player->air_spin_active = 1;
            } else {
                player->air_motion = random_air_action(player);
            }
            ticks = (int)player_motion_ticks(
                player, player_action(player, player->air_motion)->motion);
            half = ticks / 2;
            player_set_jump(player, player->stats->jump_height, half, half);
            player->speed =
                ((float)player->stats->jump_ticks / ticks) * player->speed;
            player->air_trick_active = 1;
            player->view_action = PLAYER_VIEW_HIGH;
            player->motion = player->air_motion;
            player->air_motion = ACTION_JUMP_FAST;
            play_player_voice_0_or_1(player);
        } else {
            if (player_quick_turn(player)) {
                score_spin(player);
                player->air_spin_active = 1;
                if (flags & AIR_WALL) {
                    if (player->wall_side) {
                        player->motion = ACTION_WALL_A_SPIN;
                    } else {
                        player->motion = ACTION_WALL_B_SPIN;
                    }
                    player->air_motion = ACTION_FALL;
                } else {
                    switch (player->motion) {
                    case ACTION_GRIND_A:
                        player->air_motion = ACTION_GRIND_A_SPIN;
                        break;
                    case ACTION_GRIND_B:
                        player->air_motion = ACTION_GRIND_B_SPIN;
                        break;
                    case ACTION_GRIND_C:
                        player->air_motion = ACTION_GRIND_C_SPIN;
                        break;
                    case ACTION_GRIND_D:
                        player->air_motion = ACTION_GRIND_D_SPIN;
                        break;
                    case ACTION_GRIND_E:
                        player->air_motion = ACTION_GRIND_E_SPIN;
                        break;
                    case ACTION_GRIND_F:
                        player->air_motion = ACTION_GRIND_F_SPIN;
                        break;
                    default:
                        player->air_motion = ACTION_SPIN_JUMP;
                        break;
                    }
                    player->motion = player->air_motion;
                }
            } else if (flags & AIR_WALL) {
                if (player->wall_side) {
                    player->motion = ACTION_WALL_A_JUMP;
                } else {
                    player->motion = ACTION_WALL_B_JUMP;
                }
                player->air_motion = ACTION_FALL;
            } else {
                switch (player->motion) {
                case ACTION_GRIND_A:
                    player->air_motion = ACTION_GRIND_A_JUMP;
                    break;
                case ACTION_GRIND_B:
                    player->air_motion = ACTION_GRIND_B_JUMP;
                    break;
                case ACTION_GRIND_C:
                    player->air_motion = ACTION_GRIND_C_JUMP;
                    break;
                case ACTION_GRIND_D:
                    player->air_motion = ACTION_GRIND_D_JUMP;
                    break;
                case ACTION_GRIND_E:
                    player->air_motion = ACTION_GRIND_E_JUMP;
                    break;
                case ACTION_GRIND_F:
                    player->air_motion = ACTION_GRIND_F_JUMP;
                    break;
                default:
                    speed = player->speed;
                    if (ABS(speed) > SPEED_KMH(15)) {
                        player->air_motion = ACTION_JUMP_FAST;
                    } else if (ABS(speed) > SPEED_KMH(10)) {
                        player->air_motion = ACTION_JUMP_MEDIUM;
                    } else if (ABS(speed) > 0) {
                        player->air_motion = ACTION_JUMP_SLOW;
                    } else {
                        player->air_motion = ACTION_JUMP_STILL;
                    }
                    break;
                }
                player->motion = player->air_motion;
            }
            play_player_voice_7_to_9(player);
            stats = player->stats;
            fraction = stats->rise_fraction;
            duration = stats->jump_ticks;
            player_set_jump(player, stats->jump_height, duration * fraction,
                            duration * (1 - fraction));
        }
        player->jump_held = 1;
        player->air_motion_phase = AIR_RISING;
        if (player->air_spin_active) {
            player->training_move = TRAINING_AIR_SPIN;
        }
    }

    if (flags & AIR_FALL) {
        stats = player->stats;
        player_set_fall(player, stats->jump_height,
                        stats->jump_ticks * (1 - stats->rise_fraction));
        player->air_timer = STEP_OFF_TILT_TICKS;
        player->air_motion_phase = AIR_STEPPED_OFF;
        player->air_motion = ACTION_FALL;
        if (flags & AIR_WALL) {
            if (player->wall_side) {
                player->motion = ACTION_WALL_A_DROP;
            } else {
                player->motion = ACTION_WALL_B_DROP;
            }
        } else {
            player->motion = player->air_motion;
        }
    }

    falling = flags & AIR_LOCKED_FALL;
    if (falling) {
        player->air_motion = ACTION_FALL;
        player->air_motion_phase = AIR_DESCENDING;
        if (falling) {
            stats = player->stats;
            player_set_fall(player, stats->jump_height,
                            stats->jump_ticks * (1 - stats->rise_fraction));
            player->motion = ACTION_AIR_HIT;
            player->hit_lock = 1;
        }
    }

    if (flags & AIR_WALL) {
        player->has_edge = 1;
        player->edge = player->position;
        player->edge_direction = player->wall_plane.normal;
        player->edge_direction.y = 0;
        if (player->wall_side) {
            player->probe_delta.x += -WALL_PROBE_SHIFT;
        } else {
            player->probe_delta.x += WALL_PROBE_SHIFT;
        }
    }

    grind_turn = flags & AIR_GRIND_TURN;
    if (grind_turn) {
        if (player->speed < 0) {
            if (player->heading_grade < -player->settings->grind_flat_angle) {
                player->slope_drag_active = 1;
            }
        } else {
            if (player->heading_grade > player->settings->grind_flat_angle) {
                player->slope_drag_active = 1;
            }
        }
        if (!player->slope_drag_active) {
            player->training_move = TRAINING_GRIND_JUMP;
            if (player->air_trick_active) {
                player->training_move = TRAINING_GRIND_TRICK;
            }
        }
    }
    if (flags & AIR_GRIND_OFFSET) {
        if (player->grind_stance) {
            player->probe_delta.x += GRIND_PROBE_SHIFT;
        } else {
            player->probe_delta.x += -GRIND_PROBE_SHIFT;
        }
    }

    if (flags & AIR_TILT) {
        player_set_air_tilt(player);
    }
    if (flags & AIR_ADJUST_SPEED) {
        player_adjust_air_speed(player);
    }
    if (flags & AIR_JUMP_TURN) {
        player_jump_turn(player);
    }
    if (grind_turn) {
        player_grind_turn(player);
    }
    if (flags & AIR_WALL_TURN) {
        player_wall_turn(player);
    }
    if (flags & AIR_STOP) {
        player->speed = 0;
    }
    if (flags & AIR_CHECK_TRIGGERS) {
        check_player_jump_trigger(player);
    }
    if (flags & AIR_PUSH) {
        player_prepare_push(player);
    }

    player->floor_height = player->position.y;
    player_update_air(player, SWEEP_FLIGHT);
    player->update = update_player_air;
}
