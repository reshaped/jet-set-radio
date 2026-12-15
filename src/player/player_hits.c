#include "timing.h"
#include "effect/hit.h"
#include "effect/player_effects.h"
#include "player/player_contact_motion.h"
#include "player/player_movement.h"
#include "player/player_pose.h"
#include "player/player_sound.h"
#include "player/player_hits.h"
#include "task/stage.h"
#include "motion/angles.h"
#include "player/player.h"

void update_knockdown(Player *);
void update_recovery(Player *);
void update_recovery_finish(Player *);

/* a skater above FAST_SPEED takes row a or b, and a slower one row c or d. a
 * hit stronger than STRONG_HIT takes the first of the pair */
#define FAST_SPEED SPEED_KMH(15)
#define STRONG_HIT SPEED_KMH(5)
#define SELECT_REACTION(table, a, b, c, d)                                     \
    if (player->speed > FAST_SPEED) {                                          \
        if (strength > STRONG_HIT)                                             \
            reaction = table##_##a[slot];                                      \
        else                                                                   \
            reaction = table##_##b[slot];                                      \
    } else {                                                                   \
        if (strength > STRONG_HIT)                                             \
            reaction = table##_##c[slot];                                      \
        else                                                                   \
            reaction = table##_##d[slot];                                      \
    }

#define PLAY_HIT(name, a, b, c, d)                                             \
    int name(Player *player, int slot, float strength)                         \
    {                                                                          \
        Reaction reaction;                                                     \
        player->hit_timer = player->settings->hit_ticks;                       \
        SELECT_REACTION(play_hit_reactions, a, b, c, d)                        \
        return reaction(player);                                               \
    }

PLAY_HIT(player_ground_hit_secondary, 0, 1, 2, 3)
PLAY_HIT(player_air_hit_secondary, 4, 5, 6, 7)

#define KNOCKDOWN(name, row, source, new_state, sound)                         \
    int name(Player *player, int slot, float strength)                         \
    {                                                                          \
        Knockdown reaction;                                                    \
        (void)strength;                                                        \
        player->view_action = PLAYER_VIEW_CHASE;                               \
        damage_player(player, player->stats->damage[source], 1);               \
        player_hit_vibration_13(player);                                       \
        player->angle = player->hit_angle;                                     \
        reaction = knockdown_reactions_##row[slot];                            \
        if (reaction)                                                          \
            reaction(player);                                                  \
        if (new_state)                                                         \
            player->state = new_state;                                         \
        sound(player);                                                         \
        return 1;                                                              \
    }

KNOCKDOWN(player_ground_hit_heavy, 0, DAMAGE_HEAVY, 0, player_hit_sound_3)
KNOCKDOWN(player_air_hit_heavy, 1, DAMAGE_HEAVY, 0, player_hit_sound_3)
KNOCKDOWN(player_ground_hit_knockdown, 2, DAMAGE_KNOCKDOWN,
          PLAYER_STATE_KNOCKDOWN, player_hit_sound_4)
KNOCKDOWN(player_air_hit_knockdown, 3, DAMAGE_KNOCKDOWN, PLAYER_STATE_KNOCKDOWN,
          player_hit_sound_4)
KNOCKDOWN(player_ground_hit_blast, 4, DAMAGE_BLAST, 0, player_hit_sound_4)
KNOCKDOWN(player_air_hit_blast, 5, DAMAGE_BLAST, 0, player_hit_sound_4)

void player_knockdown(Player *player, int slot, float strength)
{
    (void)slot;
    (void)strength;
    if (player->defeated) {
        player_defeat(player, ACTION_DEFEAT);
        return;
    }
    player->state = PLAYER_STATE_RECOVERY;
    player->view_action = PLAYER_VIEW_CHASE;
    player->recovery = player->stats->recovery;
    player->speed *= 0.5F;
    player->acceleration = -player->speed / player->settings->brake_ticks;
    player->fade = 1.0F;
    update_player_tilted_collision(player);
    player->hit_timer = player->settings->hit_ticks;
    player->update = update_knockdown;
    player->motion = ACTION_KNOCKDOWN;
}

#define HIT_REACTION(table, a, b, c, d)                                        \
    player_hit_vibration_12(player);                                           \
    player->angle = player->hit_angle;                                         \
    SELECT_REACTION(table, a, b, c, d)                                         \
    player_hit_sound_4(player);                                                \
    return reaction(player)

int player_ground_hit_contact(Player *player, int slot, float strength)
{
    Reaction reaction;
    player->state = PLAYER_STATE_HIT;
    player->view_action = PLAYER_VIEW_CHASE;
    damage_player(player, player->stats->damage[DAMAGE_CONTACT], 1);
    HIT_REACTION(ground_hit_reactions, 0, 1, 2, 3);
}

int player_ground_hit_trio(Player *player, int slot, float strength)
{
    Reaction reaction;
    player->state = PLAYER_STATE_HIT;
    player->view_action = PLAYER_VIEW_CHASE;
    player->secondary_timer = player->settings->hit_ticks;
    HIT_REACTION(ground_hit_reactions, 4, 5, 6, 7);
}

int player_air_hit_contact(Player *player, int slot, float strength)
{
    Reaction reaction;
    player->state = PLAYER_STATE_HIT;
    player->view_action = PLAYER_VIEW_CHASE;
    if (count_player_attackers(player)) {
        damage_player(player, player->stats->damage[DAMAGE_HELD], 1);
    } else {
        damage_player(player, player->stats->damage[DAMAGE_CONTACT], 1);
    }
    HIT_REACTION(air_hit_reactions, 0, 1, 2, 3);
}

int player_air_hit_trio(Player *player, int slot, float strength)
{
    Reaction reaction;
    player->state = PLAYER_STATE_HIT;
    player->view_action = PLAYER_VIEW_CHASE;
    player->secondary_timer = player->settings->hit_ticks;
    HIT_REACTION(air_hit_reactions, 4, 5, 6, 7);
}

#define TIMED_HIT(name, source, clip)                                          \
    int name(Player *player, int slot, float strength)                         \
    {                                                                          \
        (void)slot;                                                            \
        (void)strength;                                                        \
        player->state = PLAYER_STATE_HIT;                                      \
        player->view_action = PLAYER_VIEW_CHASE;                               \
        damage_player(player, player->stats->damage[source], 0);               \
        player->duration = 3 * GAME_TICKS_PER_SECOND;                          \
        start_player_overlay(player, clip, player->duration);                  \
        return 0;                                                              \
    }

TIMED_HIT(player_ground_hit_sequence, DAMAGE_SEQUENCE, CLIP_HIT_SEQUENCE)
TIMED_HIT(player_air_hit_sequence, DAMAGE_SEQUENCE, CLIP_HIT_SEQUENCE)
TIMED_HIT(player_ground_hit_trail, DAMAGE_TRAIL, CLIP_HIT_TRAIL)
TIMED_HIT(player_air_hit_trail, DAMAGE_TRAIL, CLIP_HIT_TRAIL)

void damage_player(Player *player, int damage, int voice)
{
    reset_player_combo(player);
    if (!(stage_flags() & STAGE_NO_HEALTH)) {
        player->health -= damage;
    }
    if (voice) {
        play_damage_voice(player);
    }
    if (player->health <= 0) {
        player->health = 0;
        player->defeated = 1;
    } else {
        player->hit_timer = player->settings->hit_ticks;
    }
}

void update_knockdown(Player *player)
{
    int slot;
    float strength;

    player_apply_hit_state(player);
    check_player_hit(player, &slot, &strength, 0);
    if (player->motion_done) {
        player->hit_timer = player->settings->hit_ticks;
        update_player_scaled_collision(player);
        player->update = update_recovery;
    } else {
        player->fade -= 1.0F / (1.5F * GAME_TICKS_PER_SECOND);
        if (player->fade < 0.0F) {
            player->fade = 0.0F;
        }
        player_brake(player);
        update_player_tilted_collision(player);
    }
}

/* the speed at which the stick moves a recovering skater */
#define RECOVERY_SPEED SPEED_KMH(5)

#pragma opt_common_subs off
void update_recovery(Player *player)
{
    int slot, has_sweep_hit, turn, stick;
    float strength, speed, step;

    has_sweep_hit = player_hit_state(player);
    check_player_hit(player, &slot, &strength, 1);
    if (player_stick_length(player->task.parent) > STICK_HALF &&
        !player->hit_lock) {
        speed = player->speed;
        if (speed < 0.0F) {
            speed = -speed;
        }
        step = (1.0F - speed / player->stats->speed_limit) *
                   player->stats->turn_scale +
               player->stats->turn_base;
        player->speed = RECOVERY_SPEED;
        stick = player_stick_angle(player->task.parent);
        turn = angle_delta(player->view->angle - stick, player->angle);
        player_lean(player, turn,
                    (float)(turn < 0 ? -turn : turn) /
                        player->stats->turn_angle);
        stick = player_stick_angle(player->task.parent);
        player->angle =
            approach_angle(player->angle, player->view->angle - stick,
                           (int)(step * TURN_RATE_UNIT));
        player->motion = ACTION_RECOVER_MOVE;
    } else {
        player->speed = 0.0F;
        player->motion = ACTION_RECOVER_IDLE;
    }
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        player->recovery -= player->stats->fast_decay;
    } else {
        player->recovery -= player->stats->decay;
    }
    if (player->recovery > 0.0F || has_sweep_hit) {
        update_player_scaled_collision(player);
    } else {
        player->motion = ACTION_RECOVER_FINISH;
        player->update = update_recovery_finish;
    }
}

#pragma opt_common_subs reset

void update_recovery_finish(Player *player)
{
    int slot;
    float strength;
    HitHandler handler;
    int hit = check_player_hit(player, &slot, &strength, 1);

    handler = player_hit_handlers[hit];
    if (handler && handler(player, slot, strength)) {
        return;
    }
    if (player->motion_done) {
        player->hit_stun_active = 1;
        player_resume(player, RESUME_FINISH_IDLE);
    }
}

#define PLAY_REACTION(name, id)                                                \
    int name(Player *player)                                                   \
    {                                                                          \
        PlayerAction *action = player_action(player, id);                      \
        int duration = (int)player_motion_ticks(player, action->motion);       \
        start_player_overlay(player, action->motion, duration);                \
        return 0;                                                              \
    }

PLAY_REACTION(play_ground_hit, ACTION_GROUND_HIT)
PLAY_REACTION(play_ground_bump_left, ACTION_GROUND_BUMP_LEFT)
PLAY_REACTION(play_ground_bump_right, ACTION_GROUND_BUMP_RIGHT)
PLAY_REACTION(play_air_hit, ACTION_AIR_HIT)
PLAY_REACTION(play_air_bump_left, ACTION_AIR_BUMP_LEFT)
PLAY_REACTION(play_air_bump_right, ACTION_AIR_BUMP_RIGHT)

int react_stagger_damage(Player *player)
{
    player_stagger_reverse_damage(player);
    return 1;
}

int react_stagger(Player *player)
{
    player_stagger_reverse(player);
    return 1;
}

#define SLOW_REACTION(name, id)                                                \
    int name(Player *player)                                                   \
    {                                                                          \
        player->motion = id;                                                   \
        player->speed *= 0.5F;                                                 \
        player->hit_lock = 1;                                                  \
        return 0;                                                              \
    }

SLOW_REACTION(set_ground_hit, ACTION_GROUND_HIT)
SLOW_REACTION(set_ground_bump_left, ACTION_GROUND_BUMP_LEFT)
/* @bug set_ground_bump_left_alt serves the IMPACT_RIGHT entries of
 * ground_hit_reactions, but sets ACTION_GROUND_BUMP_LEFT. those entries of
 * play_hit_reactions and air_hit_reactions take the right bump */
SLOW_REACTION(set_ground_bump_left_alt, ACTION_GROUND_BUMP_LEFT)

int skip_ground_reaction(Player *player)
{
    (void)player;
    return 0;
}

int set_air_hit(Player *player)
{
    player->motion = ACTION_AIR_HIT;
    player->hit_lock = 1;
    player->speed = 0.0F;
    player->vertical_speed = 0.0F;
    player->air_timer = 0;
    player->air_motion_phase = AIR_DESCENDING;
    return 0;
}

int set_air_bump_left(Player *player)
{
    player->motion = ACTION_AIR_BUMP_LEFT;
    player->hit_lock = 1;
    return 0;
}

int set_air_bump_right(Player *player)
{
    player->motion = ACTION_AIR_BUMP_RIGHT;
    player->hit_lock = 1;
    return 0;
}

int skip_air_reaction(Player *player)
{
    (void)player;
    return 0;
}

/* the seconds the view shakes after an attached hit. create_attached_hit sets
 * effect_timer to that span in ticks */
#define VIEW_SHAKE_SECONDS 0.3F

void create_attached_hit(Player *player, unsigned player_id, unsigned part)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    if (id >= 0 && parent) {
        create_task_with_arg(parent, update_attached_hit, draw_attached_hit,
                             init_attached_hit, 0, sizeof(AttachedEffect), id,
                             (void *)(unsigned long)(part | (player_id << 16)),
                             0);
    }
    player->effect_timer = GAME_TICKS_PER_SECOND * VIEW_SHAKE_SECONDS;
}

void create_billboard_hit(Player *player, unsigned player_id, unsigned part)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    (void)player;
    if (id >= 0 && parent) {
        create_task_with_arg(parent, update_billboard_hit, draw_billboard_hit,
                             init_billboard_hit, 0, sizeof(AttachedEffect), id,
                             (void *)(unsigned long)(part | (player_id << 16)),
                             0);
    }
}

void create_hit_trail(Player *player, unsigned player_id, unsigned part)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    (void)player;
    if (id >= 0 && parent) {
        create_task_with_arg(parent, update_hit_trail, draw_hit_trail,
                             init_hit_trail, 0, sizeof(TrailEffect), id,
                             (void *)(unsigned long)(part | (player_id << 16)),
                             0);
    }
}

void create_hit_sequence(Player *player, unsigned player_id)
{
    Task *parent = find_task(TASK_HUD_ROOT);
    int id =
        find_free_task_id(TASK_PLAYER_EFFECT_FIRST, TASK_PLAYER_EFFECT_LAST);
    (void)player;
    if (id >= 0 && parent) {
        create_task_with_arg(parent, update_hit_sequence, 0, init_hit_sequence,
                             0, sizeof(HitSequence), id,
                             (void *)(unsigned long)player_id, 0);
    }
}

void create_player_effects(Task *parent, int character)
{
    create_ribbon(parent, character);
    create_player_trails(parent, character);
    create_player_reflection(parent);
    create_wake_source(parent);
    create_skate_tracks(parent);
    create_player_spray(parent);
    create_grind_effect(parent, 0);
    create_grind_effect(parent, 1);
    create_player_marker(parent);
    create_skate_streak(parent, PLAYER_POINT_SKATE_A);
    create_skate_streak(parent, PLAYER_POINT_SKATE_B);
    create_skate_trail(parent, 0);
    create_skate_trail(parent, 1);
    create_skate_emitter(parent, 0);
    create_skate_emitter(parent, 1);
    create_point_spray(parent, PLAYER_POINT_GRIND_A);
    create_point_spray(parent, PLAYER_POINT_GRIND_B);
}
