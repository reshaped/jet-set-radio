#include "timing.h"
#include "player/player_contact_motion.h"
#include "player/player_hits.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "player/player.h"

void update_grind(Player *);

void enter_grind(Player *player)
{
    player->view_action = PLAYER_VIEW_GRIND;
    player_sound_9(player);
    player_update_grind(player, SWEEP_ENTER_RAIL);
    if (player->speed == 0 && player->heading_grade < 0) {
        player->speed = SPEED_KMH(1);
    }
    player->update = update_grind;
    player->grind_group = random_grind_group(player);
    player->motion = grind_action_base(player);
    player->grind_stop_timer = GAME_TICKS_PER_SECOND / 5;
    player->grind_ended = 0;
    player->voice_timer = 0;
    player->grind_yaw_offset = 0;
    player->combo_distance = 0;
    clear_trick_names(player);
    clear_player_overlay(player, 0);
    player->state = PLAYER_STATE_GRIND;
    if (player->air_spin_active) {
        player->grind_trick_window = 5;
    } else {
        player->grind_trick_window = 0;
    }
    player->training_move = TRAINING_GRIND;
    if (player->speed > SPEED_KMH(20)) {
        player->training_move = TRAINING_FAST_GRIND;
    }
}

static inline void cancel_grind(Player *player)
{
    reset_player_combo(player);
    player->heading_grade = 0;
    player->grind_ended = 1;
    set_player_air_state(player, TAKEOFF_GRIND_STOP);
}

void update_grind(Player *player)
{
    int slot;
    float strength;
    int action = player_grind_state(player);
    int hit = check_player_hit(player, &slot, &strength, 0);

    if (player_grind_hits[hit] &&
        player_grind_hits[hit](player, slot, strength)) {
        return;
    }
    try_player_spray(player);
    if (player_stage_ending(player) || player_should_defeat(player)) {
        cancel_grind(player);
    } else {
        if (player_grind_actions[action]) {
            player_grind_actions[action](player, action);
        }
        update_player_grind_trigger(player);
    }
}

void update_grind_speed(Player *player)
{
    int angle = player->heading_grade;
    HitSettings *settings = player->settings;
    int flat = settings->grind_flat_angle;
    float delta, old;

    if (angle < -flat) {
        if (angle < -settings->grind_down_angle) {
            delta = settings->grind_acceleration;
        } else {
            angle = angle < 0 ? -angle : angle;
            delta = (angle - flat) * settings->grind_acceleration /
                    (settings->grind_down_angle - flat);
        }
    } else if (angle > flat) {
        if (angle > settings->grind_up_angle) {
            delta = -settings->grind_drag - settings->grind_brake;
        } else {
            angle = angle < 0 ? -angle : angle;
            delta =
                -settings->grind_drag - (angle - flat) * settings->grind_brake /
                                            (settings->grind_up_angle - flat);
        }
        if (player->speed < settings->grind_slow_speed) {
            delta = -settings->grind_drag - settings->grind_slow_drag;
        }
    } else {
        delta = 0;
        if (player->speed < 0) {
            if (player->speed > -settings->grind_slow_speed) {
                delta = settings->grind_slow_drag;
            } else {
                delta = settings->grind_drag;
            }
        } else if (player->speed > 0) {
            if (player->speed < settings->grind_slow_speed) {
                delta = -settings->grind_slow_drag;
            } else {
                delta = -settings->grind_drag;
            }
        }
    }

    old = player->speed;
    player->speed += delta;
    if ((old > 0 && player->speed <= 0) || (old < 0 && player->speed >= 0)) {
        player->speed = 0;
    } else {
        if (player->speed > player->settings->grind_speed_limit) {
            player->speed = player->settings->grind_speed_limit;
        } else if (player->speed < -player->settings->grind_speed_limit) {
            player->speed = -player->settings->grind_speed_limit;
        }
    }
}

void resume_from_grind(Player *player, int action)
{
    player_resume(player, RESUME_LAND_SOFT);
}

void leave_grind(Player *player, int action)
{
    set_player_air_state(player, TAKEOFF_GRIND_FALL);
}

void continue_grind(Player *player, int action)
{
    player->combo_distance +=
        player->speed < 0 ? -player->speed : player->speed;
    if (player->combo_distance > player->settings->grind_score_distance) {
        score_grind(player, player->grind_group);
        if (player->grind_trick_window > 0) {
            player->grind_trick_window = player->grind_trick_window - 1;
        }
    }
    player_timed_voice(player);
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        set_player_air_state(player, TAKEOFF_GRIND_JUMP);
        return;
    }
    /* the original tests the stick, then clears the offset either way */
    if (player_stick_length(player->task.parent) > STICK_HALF) {
        player->grind_yaw_offset = 0;
    } else {
        player->grind_yaw_offset = 0;
    }
    update_grind_speed(player);
    if (player->speed == 0) {
        finish_player_combo(player);
        --player->grind_stop_timer;
        if (player->grind_stop_timer < 0) {
            player->heading_grade = 0;
            player->grind_ended = 1;
            set_player_air_state(player, TAKEOFF_GRIND_STOP);
        } else {
            player_update_grind(player, SWEEP_ALONG_RAIL);
        }
    } else {
        player_update_grind(player, SWEEP_ALONG_RAIL);
    }
}

void interrupt_grind(Player *player, int action)
{
    cancel_grind(player);
}
