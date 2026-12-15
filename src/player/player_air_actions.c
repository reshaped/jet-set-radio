#include "player/player_contact_motion.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "player/player_hits.h"
#include "player/player.h"

void update_wall_ride(Player *);

static inline void end_surface_jump(Player *player)
{
    if (player->surface_jump) {
        player->angle_x = 0;
        player->angle_z = 0;
        player->surface_jump = 0;
        player->speed = 0;
    }
}

void player_air_continue(Player *player, int action)
{
    update_player_air_motion(player, action);
    player_update_air(player, SWEEP_FLIGHT);
}

void player_air_continue_alt(Player *player, int action)
{
    end_surface_jump(player);
    update_player_air_motion(player, action);
    player_update_air(player, SWEEP_VERTICAL_STEP);
}

static inline void start_air_bump(Player *player, int id)
{
    PlayerAction *action;

    end_surface_jump(player);
    player->speed *= player->settings->air_speed_scale;
    play_player_bump_voice(player);
    play_player_hit_3(player);
    reset_player_combo(player);
    action = player_action(player, id);
    player->duration = (int)player_motion_ticks(player, action->motion);
    start_player_overlay(player, action->motion, player->duration);
    player_update_air(player, SWEEP_FLIGHT);
    player_hit_vibration_11(player);
}

void player_air_bump_left(Player *player, int action)
{
    start_air_bump(player, ACTION_AIR_BUMP_LEFT);
}

void player_air_bump_right(Player *player, int action)
{
    start_air_bump(player, ACTION_AIR_BUMP_RIGHT);
}

static inline void start_rebound(Player *player)
{
    play_player_stagger_voice(player);
    play_player_hit_3(player);
    reset_player_combo(player);
    player->motion = ACTION_AIR_HIT;
    player->hit_lock = 1;
    player->vertical_speed = 0;
    player->air_timer = 0;
    player->air_motion_phase = AIR_DESCENDING;
    player_update_air(player, SWEEP_FLIGHT);
    player_hit_vibration_11(player);
}

void player_air_rebound_reverse(Player *player, int action)
{
    end_surface_jump(player);
    player->speed = -player->speed * player->settings->rebound_scale;
    start_rebound(player);
}

void player_air_stagger_fall_reverse(Player *player, int action)
{
    end_surface_jump(player);
    play_player_stagger_voice(player);
    play_player_hit_4(player);
    player_stagger_fall_reverse(player);
}

void player_air_rebound_forward(Player *player, int action)
{
    end_surface_jump(player);
    player->speed *= player->settings->rebound_scale;
    start_rebound(player);
}

void player_air_stagger_fall_forward(Player *player, int action)
{
    end_surface_jump(player);
    play_player_stagger_voice(player);
    play_player_hit_4(player);
    player_stagger_fall_forward(player);
}

void player_air_land(Player *player, int action)
{
    land_player(player, action);
}

void player_air_enter_wall_ride(Player *player, int action)
{
    enter_wall_ride(player);
}

void player_air_enter_grind(Player *player, int action)
{
    enter_grind(player);
}

void player_air_stagger_reverse(Player *player, int action)
{
    play_player_stagger_voice(player);
    play_player_hit_3(player);
    player_stagger_reverse(player);
}

void player_air_stagger_reverse_damage(Player *player, int action)
{
    play_player_stagger_voice(player);
    play_player_hit_4(player);
    player_stagger_reverse_damage(player);
}

void player_air_stagger_forward(Player *player, int action)
{
    play_player_stagger_voice(player);
    play_player_hit_3(player);
    player_stagger_forward(player);
}

void player_air_stagger_forward_damage(Player *player, int action)
{
    play_player_stagger_voice(player);
    play_player_hit_4(player);
    player_stagger_forward_damage(player);
}

void enter_wall_ride(Player *player)
{
    player->view_action = PLAYER_VIEW_WALL;
    player_sound_18(player);
    player->air_timer = player->settings->wall_ticks;
    player->vertical_speed = 0;
    player_update_wall(player);
    player->update = update_wall_ride;
    if (player->wall_side) {
        player->motion = ACTION_WALL_A;
    } else {
        player->motion = ACTION_WALL_B;
    }
    player->combo_distance = 0;
    clear_trick_names(player);
    player->state = PLAYER_STATE_WALL_RIDE;
    clear_player_overlay(player, 0);
    player->training_move = TRAINING_WALL_RIDE;
}

void update_wall_ride(Player *player)
{
    int slot;
    float strength;
    int action = player_wall_state(player);
    int hit = check_player_hit(player, &slot, &strength, 0);

    if (player_wall_hit_handlers[hit] &&
        player_wall_hit_handlers[hit](player, slot, strength)) {
        return;
    }
    try_player_spray(player);
    if (player_wall_actions[action]) {
        player_wall_actions[action](player, action);
    }
    update_player_air_trigger(player);
}

void player_wall_drop(Player *player, int action)
{
    set_player_air_state(player, TAKEOFF_WALL_DROP);
}

void player_wall_land(Player *player, int action)
{
    land_player(player, action);
}

void player_wall_fall(Player *player, int action)
{
    set_player_air_state(player, TAKEOFF_WALL_IMPACT);
}

void player_wall_continue(Player *player, int action)
{
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        set_player_air_state(player, TAKEOFF_WALL_JUMP);
        return;
    }
    player->combo_distance +=
        player->speed < 0 ? -player->speed : player->speed;
    if (player->combo_distance > player->settings->wall_score_distance) {
        score_wall_ride(player);
    }
    --player->air_timer;
    if (player->air_timer < 0) {
        set_player_air_state(player, TAKEOFF_WALL_DROP);
    } else {
        player_update_wall(player);
    }
}

void player_wall_enter_grind(Player *player, int action)
{
    enter_grind(player);
}
