#include "timing.h"
#include "player/contact_tags.h"
#include "player/player.h"
#include "player/player_contact_motion.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "player/player_hits.h"
#include "motion/angles.h"
#include "event/attract.h"
#include "player/player_spawn.h"
#include "draw/fade.h"

void update_stagger_ground(Player *);
void update_stagger_air(Player *);
void update_respawn_fall(Player *);
void start_respawn_motion(Player *);
void finish_respawn_motion(Player *);

static inline void stagger_ground(Player *player)
{
    player->grind_ended = 1;
    player_brake(player);
    player_update_ground(player);
    player->update = update_stagger_ground;
}

static inline void stagger_damage(Player *player)
{
    damage_player(player, player->stats->damage[DAMAGE_STAGGER], 1);
    create_attached_hit(player, player->task.id, BODY_CHEST);
    player_hit_vibration_13(player);
}

static inline void reverse_speed(Player *player)
{
    player->acceleration =
        player->speed / player->settings->stagger_brake_ticks;
    player->speed *= -1.0F;
}

static inline void forward_speed(Player *player)
{
    if (player->speed < 0) {
        reverse_speed(player);
    } else {
        player->acceleration =
            -player->speed / player->settings->stagger_brake_ticks;
    }
}

void player_stagger_reverse(Player *player)
{
    player->view_action = PLAYER_VIEW_CHASE;
    reverse_speed(player);
    stagger_ground(player);
    if (has_contact_tag(player->primary_tag, hit_tag_10)) {
        player->motion = ACTION_STAGGER_REVERSE;
    } else {
        player->motion = ACTION_HIT_BACK;
    }
    reset_player_combo(player);
    player_hit_vibration_12(player);
}

void player_stagger_reverse_damage(Player *player)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    reverse_speed(player);
    stagger_ground(player);
    player->motion = ACTION_STAGGER_REVERSE;
    reset_player_combo(player);
    stagger_damage(player);
}

static inline void brake_stagger(Player *player, int motion)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    player->acceleration =
        -player->speed / player->settings->stagger_brake_ticks;
    stagger_ground(player);
    player->motion = motion;
    reset_player_combo(player);
}

void player_stagger_brake_back(Player *player)
{
    brake_stagger(player, ACTION_BRAKE_STAGGER_BACK);
    player_hit_vibration_12(player);
}

void player_stagger_forward(Player *player)
{
    player->view_action = PLAYER_VIEW_CHASE;
    forward_speed(player);
    stagger_ground(player);
    player->motion = ACTION_STAGGER_FORWARD;
    reset_player_combo(player);
    player_hit_vibration_12(player);
}

void player_stagger_forward_damage(Player *player)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    forward_speed(player);
    stagger_ground(player);
    player->motion = ACTION_STAGGER_FORWARD;
    reset_player_combo(player);
    stagger_damage(player);
}

void player_stagger_brake_forward(Player *player)
{
    brake_stagger(player, ACTION_BRAKE_STAGGER_FORWARD);
    player_hit_vibration_12(player);
}

static inline void stagger_air(Player *player)
{
    player->air_tilt = 0;
    player_update_air(player, SWEEP_FLIGHT);
    player->update = update_stagger_air;
}

static inline void start_fall(Player *player)
{
    player_set_fall(player, player->stats->stagger_height,
                    (unsigned)player->stats->stagger_ticks / 2);
    player_set_air_tilt(player);
    stagger_air(player);
}

static inline void falling_stagger(Player *player, int motion)
{
    player->acceleration =
        -player->speed / player->settings->stagger_brake_ticks;
    player->grind_ended = 1;
    start_fall(player);
    player->motion = motion;
    reset_player_combo(player);
    stagger_damage(player);
}

void player_stagger_fall_reverse(Player *player)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    player->speed *= -0.3F;
    falling_stagger(player, ACTION_LAUNCH_BACK);
}

void player_stagger_fall_forward(Player *player)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    if (player->speed < 0) {
        player->speed *= -0.3F;
    } else {
        player->speed *= 0.3F;
    }
    falling_stagger(player, ACTION_LAUNCH_FORWARD);
}

static inline void launch_player(Player *player, float speed, int motion,
                                 int tilt)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    player->speed = speed;
    player->acceleration = 0;
    player->grind_ended = 1;
    player_set_jump(player, player->stats->stagger_height,
                    (unsigned)player->stats->stagger_ticks / 2,
                    (unsigned)player->stats->stagger_ticks / 2);
    if (tilt) {
        player_set_air_tilt(player);
    }
    stagger_air(player);
    player->motion = motion;
}

static inline void slide_player(Player *player, int state, int motion,
                                int reverse)
{
    player->state = state;
    player->view_action = PLAYER_VIEW_CHASE;
    if (reverse) {
        player->acceleration = player->speed / player->settings->brake_ticks;
        player->speed *= -1.0F;
    } else {
        player->acceleration = -player->speed / player->settings->brake_ticks;
    }
    player->grind_ended = 1;
    player_update_ground(player);
    player->update = update_stagger_ground;
    player->motion = motion;
}

static inline void drop_player(Player *player, int motion)
{
    player->state = PLAYER_STATE_STAGGER;
    player->view_action = PLAYER_VIEW_CHASE;
    player->speed *= 0.3F;
    player->acceleration = 0;
    player->grind_ended = 1;
    start_fall(player);
    player->motion = motion;
}

void knockdown_launch_back(Player *player)
{
    launch_player(player, -SPEED_KMH(20), ACTION_LAUNCH_BACK, 1);
}
void knockdown_slide_back_a(Player *player)
{
    slide_player(player, PLAYER_STATE_STAGGER, ACTION_STAGGER_REVERSE, 1);
}
void knockdown_slide_back_b(Player *player)
{
    slide_player(player, PLAYER_STATE_HIT, ACTION_HIT_BACK, 1);
}
void knockdown_launch_forward(Player *player)
{
    launch_player(player, SPEED_KMH(20), ACTION_LAUNCH_FORWARD, 1);
}
void knockdown_slide_forward_a(Player *player)
{
    slide_player(player, PLAYER_STATE_STAGGER, ACTION_STAGGER_FORWARD, 0);
}
void knockdown_slide_forward_b(Player *player)
{
    slide_player(player, PLAYER_STATE_HIT, ACTION_BRAKE_STAGGER_BACK, 0);
}
void knockdown_air_launch_back(Player *player)
{
    launch_player(player, -SPEED_KMH(20), ACTION_LAUNCH_BACK, 1);
}
void knockdown_drop_back(Player *player)
{
    drop_player(player, ACTION_STAGGER_REVERSE);
}
void knockdown_air_launch_forward(Player *player)
{
    launch_player(player, SPEED_KMH(20), ACTION_LAUNCH_FORWARD, 0);
}
void knockdown_drop_forward(Player *player)
{
    drop_player(player, ACTION_LAUNCH_FORWARD);
}

void player_stagger_hit(Player *player)
{
    brake_stagger(player, ACTION_FALL_DAMAGE);
    damage_player(player, player->stats->damage[DAMAGE_LANDING], 1);
    create_attached_hit(player, player->task.id, BODY_CHEST);
}

void player_start_respawn(Player *player)
{
    player->view_action = PLAYER_VIEW_CHASE;
    player->active_respawn = *player->respawn;
    player->respawn_timer = GAME_TICKS_PER_SECOND;
    player->motion = ACTION_RESPAWN_FALL;
    damage_player(player, player->stats->damage[DAMAGE_RESPAWN], 0);
    if (player->defeated) {
        player_defeat(player, ACTION_RESPAWN_FALL);
    } else {
        if (!(player->flags & PLAYER_SECONDARY) && !attract_playback) {
            fade_screen(0xff000000, 1.0F / GAME_TICKS_PER_SECOND);
        }
        player->update = update_respawn_fall;
        player->state = PLAYER_STATE_STAGGER;
    }
}

static inline void protect_player(Player *player)
{
    if (!player->defeated && player->hit_timer > 0) {
        player->hit_timer = player->settings->hit_ticks;
    }
}

void update_stagger_ground(Player *player)
{
    int slot, ground, hit;
    float strength;
    HitHandler handler;
    PlayerMove move;

    protect_player(player);
    ground = player_ground_state(player);
    hit = check_player_hit(player, &slot, &strength, 1);
    handler = player_ground_hits[hit];
    if (handler && handler(player, slot, strength)) {
        return;
    }
    move = player_ground_moves[ground];
    if (move) {
        move(player);
    }
}

void update_stagger_air(Player *player)
{
    int slot, air, hit;
    float strength;
    HitHandler handler;
    PlayerMove move;

    protect_player(player);
    air = player_air_state(player);
    if (player->respawn) {
        player_start_respawn(player);
        return;
    }
    hit = check_player_hit(player, &slot, &strength, 1);
    handler = player_air_hits[hit];
    if (handler && handler(player, slot, strength)) {
        return;
    }
    move = player_air_moves[air];
    if (move) {
        move(player);
    }
}

void player_leave_ground(Player *player)
{
    start_fall(player);
    if (player_staggered_back(player)) {
        player->motion = ACTION_FALL_BACK;
    } else {
        player->motion = ACTION_FALL_FORWARD;
    }
}

/* ground_recovery's turn a tick toward Player.surface_heading. while the speed
 * is negative, it turns toward the reverse */
enum { SURFACE_TURN_STEP = 5 * ANGLE_FULL_TURN / 360 };

#pragma opt_common_subs off
#pragma opt_dead_assignments off
static inline void ground_recovery(Player *player, int stop)
{
    if (player->motion_done) {
        if (player->defeated) {
            player_defeat(player, ACTION_DEFEAT);
        } else {
            player_resume(player, RESUME_FINISH_IDLE);
        }
        return;
    }

    if (has_contact_tag(player->primary_tag, hit_tag_10)) {
        if (player->speed >= 0) {
            /* the store goes through a pointer to Player.angle, where the
             * else arm names the field */
            int *heading = &player->angle;
            *heading = approach_angle(player->angle, player->surface_heading,
                                      SURFACE_TURN_STEP);
        } else {
            player->angle = approach_angle(
                player->angle, player->surface_heading + ANGLE_HALF_TURN,
                SURFACE_TURN_STEP);
        }
    } else if (stop) {
        player->speed = 0;
        player->acceleration = 0;
    } else {
        player_brake(player);
    }
    player_update_ground(player);
}

void player_turn_ground(Player *player)
{
    ground_recovery(player, 0);
}
void player_stop_ground(Player *player)
{
    ground_recovery(player, 1);
}
#pragma opt_dead_assignments reset
#pragma opt_common_subs reset

void player_fall_air(Player *player)
{
    player->vertical_speed -= player->gravity;
    if (player->vertical_speed < -player->stats->fall_speed_limit) {
        player->vertical_speed = -player->stats->fall_speed_limit;
    }
    player_update_air(player, SWEEP_FLIGHT);
}

void player_land_air(Player *player)
{
    player->acceleration = -player->speed / player->settings->brake_ticks;
    player_hit_sound_3(player);
    player_update_ground(player);
    player->update = update_stagger_ground;
    if (player_staggered_back(player)) {
        player->motion = ACTION_LAND_BACK;
    } else {
        player->motion = ACTION_LAND_FORWARD;
    }
}

void player_damp_air(Player *player)
{
    player->speed *= -1.0F;
    player->acceleration *= -1.0F;
    if (player_staggered_back(player)) {
        player->motion = ACTION_LAUNCH_FORWARD;
    } else {
        player->motion = ACTION_LAUNCH_BACK;
    }
    player_update_air(player, SWEEP_FLIGHT);
}

void update_respawn_fall(Player *player)
{
    PlayerSpawn spawn;

    player->position.x += player->active_respawn.velocity.x;
    player->position.y += player->active_respawn.velocity.y;
    player->position.z += player->active_respawn.velocity.z;
    player->respawn_timer--;
    if (player->respawn_timer < 0) {
        spawn.character = player->character;
        spawn.speed = 0;
        spawn.position = player->active_respawn.position;
        spawn.rotation.x = player->active_respawn.rotation.x;
        spawn.rotation.y = player->active_respawn.rotation.y;
        spawn.rotation.z = player->active_respawn.rotation.z;
        player_reset_spawn(player, &spawn, 1);
        player->view_action = PLAYER_VIEW_RESPAWN;
        player->motion = ACTION_RESPAWN_LAND;
        player->update = start_respawn_motion;
        if (!(player->flags & PLAYER_SECONDARY) && !attract_playback) {
            fade_screen(0xff000000, -1.0F / GAME_TICKS_PER_SECOND);
        }
    }
}

void start_respawn_motion(Player *player)
{
    player_sound_40(player);
    player->update = finish_respawn_motion;
}

void finish_respawn_motion(Player *player)
{
    if (player->motion_done) {
        player_resume(player, RESUME_FINISH_IDLE);
    }
}
