#include "timing.h"
#include "player/player_movement.h"
#include "motion/angles.h"
#include "player/player_heading.h"
#include "system/member_offset.h"

#define READ_INT(type, owner, field)                                           \
    (*(const int *)((const char *)(owner) + MEMBER_OFFSET(type, field)))

/* FALL_DROP and LONG_FALL_DROP are the drops below air_peak_y that start the
 * fall and the long fall. land_player lands a long fall only within
 * LONG_FALL_LANDING_TICKS of its start, and staggers the skater after */
#define FALL_DROP 17.0F
#define LONG_FALL_DROP 56.0F
#define LONG_FALL_LANDING_TICKS (3 * GAME_TICKS_PER_SECOND / 5)

#pragma opt_propagation off

void update_player_air_motion(Player *player, int action)
{
    int turn, dropping;
    float y, fraction;
    HitStats *stats;
    unsigned ticks;

    switch (READ_INT(Player, player, air_motion_phase)) {
    case AIR_RISING:
        ++player->air_timer;
        if (player->jump_held || player->air_trick_active ||
            player->air_timer < player->stats->min_rise_ticks) {
            player->vertical_speed -= player->rise_gravity;
        } else {
            player->vertical_speed = 0;
        }
        if (count_player_attackers(player) &&
            player->air_timer > player->stats->held_rise_ticks) {
            player->vertical_speed = 0;
        }
        if (player->vertical_speed <= 0) {
            player->air_motion_phase = AIR_DESCENDING;
            if (!player->air_trick_active) {
                switch (READ_INT(Player, player, air_motion)) {
                case ACTION_JUMP_FAST:
                    player->air_motion = ACTION_DESCEND_FAST;
                    break;
                case ACTION_JUMP_MEDIUM:
                    player->air_motion = ACTION_DESCEND_MEDIUM;
                    break;
                case ACTION_JUMP_SLOW:
                    player->air_motion = ACTION_DESCEND_SLOW;
                    break;
                case ACTION_JUMP_STILL:
                    player->air_motion = ACTION_DESCEND_STILL;
                    break;
                case ACTION_SPIN_JUMP:
                    player->air_motion = ACTION_SPIN_DESCENT;
                    break;
                case ACTION_GRIND_A_SPIN:
                    player->air_motion = ACTION_GRIND_A_DESCENT;
                    break;
                case ACTION_GRIND_B_SPIN:
                    player->air_motion = ACTION_GRIND_B_DESCENT;
                    break;
                case ACTION_GRIND_C_SPIN:
                    player->air_motion = ACTION_GRIND_C_DESCENT;
                    break;
                case ACTION_GRIND_D_SPIN:
                    player->air_motion = ACTION_GRIND_D_DESCENT;
                    break;
                case ACTION_GRIND_E_SPIN:
                    player->air_motion = ACTION_GRIND_E_DESCENT;
                    break;
                case ACTION_GRIND_F_SPIN:
                    player->air_motion = ACTION_GRIND_F_DESCENT;
                    break;
                case ACTION_WALL_A_SPIN:
                    player->air_motion = ACTION_WALL_A_DESCENT;
                    break;
                case ACTION_WALL_B_SPIN:
                    player->air_motion = ACTION_WALL_B_DESCENT;
                    break;
                default:
                    player->air_motion = ACTION_DESCEND_FAST;
                    break;
                }
                player->motion = player->air_motion;
            }
        }
        break;
    case AIR_STEPPED_OFF:
    case AIR_FALLING:
        player->vertical_speed -= player->gravity;
        if (player->air_timer > 0) {
            --player->air_timer;
            if (!player->air_timer) {
                player->air_tilt = 0;
            }
        }
        if (player->air_peak_y - player->position.y > LONG_FALL_DROP) {
            player->air_timer = LONG_FALL_LANDING_TICKS;
            player->air_motion_phase = AIR_LONG_FALL;
            player->motion = ACTION_LONG_FALL;
        }
        break;
    case AIR_DESCENDING:
        player->air_tilt = 0;
        if (player->air_trick_active || player->jump_held) {
            player->vertical_speed -= player->gravity;
        } else {
            player->vertical_speed -=
                player->gravity * player->stats->gravity_scale;
        }
        y = player->position.y;
        dropping = player->air_peak_y - y > FALL_DROP;
        /* the fall starts at the jump's launch speed, downward */
        if ((dropping && !player->surface_jump) ||
            (y < player->floor_height && player->surface_jump)) {
            player->air_motion_phase = AIR_FALLING;
            player->air_timer = 0;
            player->motion = ACTION_FALL;
            stats = player->stats;
            fraction = stats->rise_fraction;
            ticks = stats->jump_ticks;
            player_set_jump(player, stats->jump_height, ticks * fraction,
                            ticks * (1.0F - fraction));
            player->vertical_speed = -player->vertical_speed;
        }
        break;
    case AIR_LONG_FALL:
        player->vertical_speed -= player->gravity;
        if (player->air_timer > 0) {
            --player->air_timer;
        }
        break;
    }

    if (player->surface_jump) {
        unsigned offset = HEADING_OFFSET;
        player->angle = approach_angle(HEADING(player, offset),
                                       player->surface_jump_turn[0],
                                       player->surface_jump_turn[1]);
    } else if (player_stick_length(player->task.parent) > 0.5F) {
        turn = player_stick_turn(player);
        if ((turn < 0 ? -turn : turn) < player->stats->air_turn_limit) {
            if (player->speed < player->stats->air_min_speed) {
                player->speed += player->stats->air_min_speed;
                if (player->speed > player->stats->air_min_speed) {
                    player->speed = player->stats->air_min_speed;
                }
            }
            if (turn < -READ_INT(HitStats, player->stats, air_turn_start)) {
                player->angle += player->stats->air_turn_step;
            }
            if (turn > player->stats->air_turn_start) {
                player->angle -= player->stats->air_turn_step;
            }
        } else {
            player->speed -= player->stats->air_brake;
            if (player->speed < 0) {
                player->speed = 0;
            }
        }
    }

    if (player->vertical_speed < -player->stats->fall_speed_limit) {
        player->vertical_speed = -player->stats->fall_speed_limit;
    }
    if (player->position.y > player->air_peak_y) {
        player->air_peak_y = player->position.y;
    }
}
