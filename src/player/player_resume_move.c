#include "timing.h"
#include "player/contact_tags.h"
#include "player/player.h"
#include "player/player_contact_motion.h"
#include "player/player_hits.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "motion/angles.h"
#include "player/player_heading.h"

#pragma opt_common_subs off
#pragma opt_propagation off

void player_ground_leave(Player *player)
{
    if (has_contact_tag(player->primary_tag, hit_tag_10)) {
        player->primary_tag = 6;
        player->heading_grade = 0;
        player->angle_x = 0;
        player->angle_z = 0;
        player->braking = 1;
        player->finish_brake_motion = 1;
        player->acceleration =
            -player->speed / player->settings->surface_exit_brake_ticks;
        player->motion = ACTION_BRAKE_TURN;
        player_update_ground(player);
    } else {
        set_player_air_state(player, TAKEOFF_GROUND_FALL);
    }
}

static inline void register_follow_here(Player *player)
{
    player->follow_angle = player->angle;
    player->follow_position = player->position;
    player_register_follow(player);
}

void player_ground_skate(Player *player)
{
    int too_far;
    player->ground_ticks++;
    if (player->ground_ticks == 6) {
        check_player_ground_trigger(player);
    }

    if (player_stick_length(player->task.parent) > STICK_FULL) {
        int delta;
        unsigned offset;
        player->training_move = TRAINING_SKATE;
        offset = HEADING_OFFSET;
        delta = angle_delta(HEADING(player, offset), player->event_angle);
        if ((delta < 0 ? -angle_delta(player->angle, player->event_angle)
                       : angle_delta(player->angle, player->event_angle)) <
            3 * ANGLE_FULL_TURN / 360) {
            player->training_move = TRAINING_SKATE_STRAIGHT;
        }
    }
    player->event_angle = player->angle;

    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        if (has_contact_tag(player->primary_tag, hit_tag_10)) {
            HitStats *stats = player->stats;
            if (player->heading_grade > stats->surface_jump_angle &&
                player->speed > stats->trail_speed_8) {
                set_player_air_state(player, TAKEOFF_SURFACE_JUMP);
                return;
            }
        }
        set_player_air_state(player, TAKEOFF_GROUND_JUMP);
        return;
    }

    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_R) &&
        player_stick_length(player->task.parent) > STICK_FULL &&
        !player->alternate_tricks &&
        !has_contact_tag(player->primary_tag, hit_tags_5_31_61) &&
        !player->boost_cooldown) {
        player->boost_timer = player->settings->boost_ticks;
        player->boost_cooldown = player->settings->boost_ticks;
        player->training_move = TRAINING_BOOST;
    }

    if (follow_moving_target(player, &too_far)) {
        if (player_turning(player)) {
            player->speed *= 0.5F;
            player->follow_disabled = 1;
            player->follow_angle = player->angle;
            player->follow_position = player->position;
        } else {
            player->follow_turn_locked = 1;
            player->motion = ACTION_FOLLOW_TURN;
        }
    } else {
        update_player_movement(player, too_far, 0);
        player->follow_angle = player->angle;
        player->follow_position = player->position;
    }
    player_update_ground(player);
    player_register_follow(player);
}

#pragma opt_common_subs reset
#pragma opt_propagation reset

void player_ground_slope(Player *player)
{
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        set_player_air_state(player, TAKEOFF_GROUND_JUMP);
        return;
    }
    update_player_movement(player, 0, 1);
    player_update_ground(player);
    register_follow_here(player);
}

static inline void play_ground_bump(Player *player, int action)
{
    PlayerAction *pose;
    player->speed *= player->settings->bump_speed_scale;
    play_player_bump_voice(player);
    play_player_hit_3(player);
    pose = player_action(player, action);
    start_player_overlay(player, pose->motion,
                         (int)player_motion_ticks(player, pose->motion));
    player_update_ground(player);
    register_follow_here(player);
    player_hit_vibration_11(player);
}

void player_ground_bump_left(Player *player)
{
    play_ground_bump(player, ACTION_GROUND_BUMP_LEFT);
}

void player_ground_bump_right(Player *player)
{
    play_ground_bump(player, ACTION_GROUND_BUMP_RIGHT);
}

void player_ground_enter_wall_ride(Player *player)
{
    enter_wall_ride(player);
}

void player_ground_enter_grind(Player *player)
{
    enter_grind(player);
}

#define STAGGER(name, sound, response)                                         \
    void name(Player *player)                                                  \
    {                                                                          \
        play_player_stagger_voice(player);                                     \
        sound(player);                                                         \
        response(player);                                                      \
    }

/* 25 km/h: SPEED_KMH(25) at 30 ticks a second, scaled to the tick rate */
#define BRAKE_STAGGER_SPEED (2.3148148F * MOTION_STEP)

#define FAST_STAGGER(name, response)                                           \
    void name(Player *player)                                                  \
    {                                                                          \
        if (player->speed >= BRAKE_STAGGER_SPEED) {                            \
            response(player);                                                  \
            play_player_stagger_voice(player);                                 \
        } else {                                                               \
            player->motion = ACTION_GROUND_HIT;                                \
            player->speed *= 0.5F;                                             \
            player->hit_lock = 1;                                              \
            player_update_ground(player);                                      \
            register_follow_here(player);                                      \
            play_player_bump_voice(player);                                    \
            player_hit_vibration_11(player);                                   \
        }                                                                      \
    }

STAGGER(player_ground_stagger_reverse, play_player_hit_3,
        player_stagger_reverse)
STAGGER(player_ground_stagger_reverse_damage, play_player_hit_4,
        player_stagger_reverse_damage)
FAST_STAGGER(player_ground_stagger_brake_reverse, player_stagger_brake_back)
STAGGER(player_ground_stagger_forward, play_player_hit_3,
        player_stagger_forward)
STAGGER(player_ground_stagger_forward_damage, play_player_hit_4,
        player_stagger_forward_damage)
FAST_STAGGER(player_ground_stagger_brake_forward, player_stagger_brake_forward)
