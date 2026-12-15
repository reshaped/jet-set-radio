#include "player/contact_tags.h"
#include "player/player.h"
#include "player/player_movement.h"
#include "player/player_sound.h"
#include "motion/angles.h"
#include "player/player_heading.h"

void update_ground_acceleration(Player *, int);
void start_turn_brake(Player *);

/* off a hit_tag_10 surface, with the stick short of STICK_HALF, a steep grade
 * turns the heading toward Player.surface_heading. a grade is steep past
 * stats->grades[1].angle one way or grades[3].angle the other. a heading
 * more than 135 degrees off surface_heading turns toward its reverse. below
 * STEEP_SLOPE a tick turns a fifth of the grade, or a ninth under the right
 * trigger. from STEEP_SLOPE on a tick turns STEEP_TURN, or STEEP_SPRINT_TURN
 * under the trigger */
enum {
    STEEP_SLOPE = 35 * ANGLE_FULL_TURN / 360,
    STEEP_TURN = 5 * ANGLE_FULL_TURN / 360,
    STEEP_SPRINT_TURN = ANGLE_FULL_TURN / 720
};

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define TURN_RATE(base, scale)                                                 \
    ((1.0F - ABS(player->speed) / player->stats->speed_limit) *                \
         player->stats->scale +                                                \
     player->stats->base)

#define LIMIT_SPEED(limit)                                                     \
    do {                                                                       \
        float top = (limit);                                                   \
        if (player->speed > top)                                               \
            player->speed = top;                                               \
        top = -(limit);                                                        \
        if (player->speed < top)                                               \
            player->speed = top;                                               \
    } while (0)

#pragma opt_common_subs off
#pragma opt_propagation off

void update_player_movement(Player *player, int too_far, int special)
{
    float step;
    int stick, turn;

    if (player_stick_length(player->task.parent) > STICK_DEAD_ZONE) {
        player->contact_brake_latched = 0;
        if (player->right_trigger_held) {
            if (has_contact_tag(player->primary_tag, hit_tag_10)) {
                step = TURN_RATE(surface_sprint_turn_base,
                                 surface_sprint_turn_scale);
            } else {
                step = TURN_RATE(sprint_turn[0], sprint_turn[1]);
            }
        } else {
            if (has_contact_tag(player->primary_tag, hit_tag_10)) {
                step = TURN_RATE(surface_turn_base, surface_turn_scale);
            } else {
                step = TURN_RATE(turn_base, turn_scale);
            }
        }

        if (player->braking) {
            if (player_turning(player) ||
                (player->finish_brake_motion && !player->motion_done)) {
                player_brake(player);
                if (player->motion_done) {
                    player->braking = 0;
                    player->motion = ACTION_IDLE;
                }
            } else {
                player->braking = 0;
                player->finish_brake_motion = 0;
                player->turn_lockout = 1;
                player->hit_lock = 0;
                switch (player->motion) {
                case ACTION_BRAKE_TURN:
                case ACTION_BRAKE_FAST:
                    if (player_quick_turn(player)) {
                        check_player_quick_turn_trigger(player);
                        player->motion = ACTION_QUICK_TURN;
                        player->quick_turn_timer = 3;
                        player->hit_lock = 1;
                        player->training_move = TRAINING_QUICK_TURN;
                    }
                    break;
                }
            }
        } else if (player_turning(player) && !player->turn_lockout) {
            start_turn_brake(player);
        } else {
            stick = player_stick_angle(player->task.parent);
            turn = angle_delta(player->view->angle - stick, player->angle);
            player_lean(player, turn,
                        (float)ABS(turn) / player->stats->turn_angle);
            stick = player_stick_angle(player->task.parent);
            player->angle =
                approach_angle(player->angle, player->view->angle - stick,
                               (int)(step * TURN_RATE_UNIT));
            if (!player_turning(player)) {
                player->turn_lockout = 0;
            }
            update_ground_acceleration(player, too_far);
            if (!player->hit_lock) {
                if (has_contact_tag(player->primary_tag, hit_tags_5_31_61)) {
                    if (ABS(angle_delta(player->angle,
                                        player->surface_heading)) <
                        ANGLE_QUARTER_TURN) {
                        player->motion = ACTION_SLOPE_FORWARD;
                    } else {
                        player->motion = ACTION_SLOPE_REVERSE;
                    }
                } else if (has_contact_tag(player->primary_tag,
                                           hit_tags_10_9) &&
                           player->speed > player->stats->trail_speed_8) {
                    player->motion = ACTION_SURFACE_RUN;
                } else if (player->right_trigger_held &&
                           !player->head_on_contact) {
                    player->motion = ACTION_SPRINT;
                } else {
                    player->motion = ACTION_SKATE;
                }
            }
        }
        player->idle_ticks = 0;
    } else if (player->braking) {
        player_brake(player);
        if (player->motion_done) {
            player->braking = 0;
            player->motion = ACTION_IDLE;
        }
    } else if (!player->contact_brake_latched &&
               ((player_stick_released(player) &&
                 player->speed < player->settings->release_brake_speed) ||
                player->head_on_contact)) {
        player->braking = 1;
        player->turn_lockout = 0;
        player->acceleration =
            -player->speed / player->settings->release_brake_ticks;
        player->contact_brake_latched = player->head_on_contact;
        player->motion = ACTION_BRAKE_RELEASE;
    } else {
        update_ground_acceleration(player, too_far);
        if (player->speed != 0) {
            if (!player->hit_lock) {
                if (has_contact_tag(player->primary_tag, hit_tags_5_31_61)) {
                    if (ABS(angle_delta(player->angle,
                                        player->surface_heading)) <
                        ANGLE_QUARTER_TURN) {
                        player->motion = ACTION_SLOPE_FORWARD;
                    } else {
                        player->motion = ACTION_SLOPE_REVERSE;
                    }
                } else {
                    player->motion = ACTION_COAST;
                }
            }
        } else {
            if (!count_player_attackers(player)) {
                player->idle_ticks++;
            }
            player->state = PLAYER_STATE_IDLE;
            if (!player->hit_lock) {
                if (player->idle_ticks < player->settings->idle_delay) {
                    player->motion = ACTION_IDLE;
                } else if (player->idle_ticks <
                           player->settings->long_idle_delay) {
                    player->motion = ACTION_IDLE_WAIT;
                } else {
                    player->motion = ACTION_IDLE_LONG;
                }
            }
        }
    }

    if (player->contact_speed_limit > 0) {
        LIMIT_SPEED(player->contact_speed_limit);
    }
    if (has_contact_tag(player->primary_tag, hit_tags_5_31_61)) {
        if (player->slope_angle >= 0) {
            LIMIT_SPEED(player->settings->positive_slope_limit);
        } else {
            LIMIT_SPEED(player->settings->negative_slope_limit);
        }
    }

    if (player->contact_brake_latched) {
        return;
    }
    if (has_contact_tag(player->primary_tag, hit_tag_10)) {
        HitStats *stats = player->stats;
        if (player->speed < stats->surface_turn_speed) {
            unsigned offset = HEADING_OFFSET;
            player->angle =
                approach_angle(HEADING(player, offset), player->surface_heading,
                               stats->slow_surface_turn_step);
        } else {
            unsigned offset = HEADING_OFFSET;
            player->angle =
                approach_angle(HEADING(player, offset), player->surface_heading,
                               stats->fast_surface_turn_step);
        }
    } else if (player_stick_length(player->task.parent) < STICK_HALF) {
        int slope = player->surface_slope;
        if (slope > player->stats->grades[1].angle ||
            slope < -player->stats->grades[3].angle) {
            /* direction is surface_slope again, so each
             * (direction < 0 ? -slope : slope) is slope's magnitude */
            int direction = player->surface_slope;
            if ((direction < 0 ? -slope : slope) < STEEP_SLOPE) {
                if (player->right_trigger_held) {
                    turn = (direction < 0 ? -slope : slope) / 9;
                } else {
                    turn = (direction < 0 ? -slope : slope) / 5;
                }
            } else {
                if (player->right_trigger_held) {
                    turn = STEEP_SPRINT_TURN;
                } else {
                    turn = STEEP_TURN;
                }
            }
            if (ABS(angle_delta(player->angle, player->surface_heading)) <=
                3 * ANGLE_FULL_TURN / 8) {
                player->angle = approach_angle(player->angle,
                                               player->surface_heading, turn);
            } else {
                player->angle = approach_angle(
                    player->angle, player->surface_heading + ANGLE_HALF_TURN,
                    turn);
            }
        }
    }
}

#pragma opt_common_subs reset
#pragma opt_propagation reset

void update_ground_acceleration(Player *player, int too_far)
{
    float stick, limit, target, change, accel;
    int slope, special;

    stick = player_stick_length(player->task.parent);
    if (stick < STICK_DEAD_ZONE) {
        stick = 0;
    }
    if (stick > STICK_FULL) {
        stick = 1;
    }
    special = has_contact_tag(player->primary_tag, hit_tags_10_9) != 0;
    if (count_player_attackers(player)) {
        if (player->right_trigger_held) {
            limit = player->stats->restrained_sprint_speed;
        } else {
            limit = player->stats->restrained_speed;
        }
    } else if (player->duration > 0) {
        if (player->right_trigger_held) {
            limit = player->stats->timed_sprint_speed;
        } else {
            limit = player->stats->timed_skate_speed;
        }
    } else {
        float scale = too_far ? 2.0F : 1.0F;
        if (player->right_trigger_held) {
            limit = player->stats->sprint_speed * scale;
        } else {
            limit = player->stats->skate_speed * scale;
        }
    }

    /* stats->grades shapes the target speed by Player.heading_grade, the
     * grade along the heading. uphill, the target loses up to entry 0's speed
     * between entry 1's angle and entry 0's. past entry 0's angle the target
     * is entry 0's speed backward. downhill, the target gains up to entry 2's
     * speed between the angles of entries 3 and 2. on a hit_tags_10_9
     * surface, entries 1 and 3 give the speed lost or gained by a quarter
     * turn */
    slope = player->heading_grade;
    if (slope > player->stats->grades[1].angle) {
        if (special) {
            target = stick * limit -
                     (slope - player->stats->grades[1].angle) *
                         player->stats->grades[1].speed /
                         (ANGLE_QUARTER_TURN - player->stats->grades[1].angle);
        } else if (slope > player->stats->grades[0].angle) {
            target = -player->stats->grades[0].speed;
        } else {
            target = stick * limit - (slope - player->stats->grades[1].angle) *
                                         player->stats->grades[0].speed /
                                         (player->stats->grades[0].angle -
                                          player->stats->grades[1].angle);
        }
    } else if (slope < -player->stats->grades[3].angle) {
        slope = ABS(slope);
        if (special) {
            target = stick * limit +
                     (slope - player->stats->grades[3].angle) *
                         player->stats->grades[3].speed /
                         (ANGLE_QUARTER_TURN - player->stats->grades[3].angle);
        } else if (slope > player->stats->grades[2].angle) {
            target = stick * limit + player->stats->grades[2].speed;
        } else {
            target = stick * limit + (slope - player->stats->grades[3].angle) *
                                         player->stats->grades[2].speed /
                                         (player->stats->grades[2].angle -
                                          player->stats->grades[3].angle);
        }
    } else {
        target = limit * stick;
    }

    change = target - player->speed;
    accel =
        player->stats->acceleration_step * change / player->stats->speed_limit;
    if (accel >= 0) {
        player->turn_motion_rate = change / player->stats->sprint_speed + 1.0F;
    } else {
        player->turn_motion_rate = 1.0F;
        if (stick == 0 && player->right_trigger_held) {
            accel *= player->stats->sprint_coast_scale;
        }
    }
    if (player->boost_timer && accel > 0) {
        accel *= player->settings->boost_acceleration_scale;
    }
    if (player->contact_brake_latched) {
        accel = 0;
    }
    player->speed += accel;
    if (target == 0 && ABS(player->speed) < player->stats->acceleration_step) {
        player->speed = 0;
    }
    if (player->speed > player->stats->speed_limit) {
        player->speed = player->stats->speed_limit;
    }
    if (player->speed < -player->stats->speed_limit) {
        player->speed = -player->stats->speed_limit;
    }
}

void start_turn_brake(Player *player)
{
    player->braking = 1;
    player->turn_lockout = 0;
    player->finish_brake_motion = 0;
    if (player->speed <= 0) {
        player->acceleration =
            -player->speed / player->settings->reverse_turn_brake_ticks;
        player->motion = ACTION_BRAKE_REVERSE;
    } else if (player->speed < player->settings->speed_steps[2][0]) {
        player->acceleration =
            -player->speed / player->settings->speed_steps[2][1];
        player->motion = ACTION_BRAKE_SLOW;
    } else if (player->speed < player->settings->speed_steps[1][0]) {
        player->acceleration =
            -player->speed / player->settings->speed_steps[1][1];
        player->motion = ACTION_BRAKE_TURN;
        player->training_move = TRAINING_BRAKE;
    } else if (player->speed < player->settings->speed_steps[0][0]) {
        player->acceleration =
            -player->speed / player->settings->speed_steps[0][1];
        player->motion = ACTION_BRAKE_FAST;
        player_sound_12(player);
        player->training_move = TRAINING_BRAKE;
    } else {
        player->acceleration =
            -player->speed / player->settings->fast_turn_brake_ticks;
        player->motion = ACTION_BRAKE_FAST;
        player_sound_12(player);
        player->training_move = TRAINING_BRAKE;
    }
}
