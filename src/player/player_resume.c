#include "player/contact_tags.h"
#include "player/player.h"
#include "player/player_contact_motion.h"
#include "player/player_input.h"
#include "player/player_movement.h"
#include "player/player_hits.h"
#include "player/player_graffiti.h"

void update_resumed_player(Player *);

/* update_resumed_player knocks the skater down at this many attackers: one
 * in each of Player.attackers' three slots */
enum { KNOCKDOWN_ATTACKERS = 3 };

void player_resume(Player *player, int resume)
{
    PlayerMove init;
    player->view_action = PLAYER_VIEW_CHASE;
    player->braking = 0;
    player->finish_brake_motion = 0;
    player->turn_lockout = 0;
    player_update_ground(player);
    player->follow_angle = player->angle;
    player->follow_position = player->position;
    player_register_follow(player);
    player->follow_disabled = 0;
    player->update = update_resumed_player;
    player->boost_timer = 0;
    player->boost_cooldown = 0;
    player->grind_ended = 0;
    player->idle_ticks = 0;
    player->contact_brake_latched = 0;
    player->vertical_speed = 0;
    player->follow_turn_locked = 0;
    player->ground_ticks = 0;
    player->quick_turn_timer = 0;
    init = player_resume_initializers[resume];
    if (init) {
        init(player);
    }
}

#pragma opt_common_subs off

void update_resumed_player(Player *player)
{
    int slot, ground, hit, handled, flags;
    float strength;
    HitHandler handler;
    PlayerMove move;

    player->state = PLAYER_STATE_SKATE;
    flags = player->flags;
    if ((flags & PLAYER_FINISH_ON_TAG) && player->stage_target &&
        player->stage_target->stroke) {
        player_target_finish(player);
        return;
    }
    if ((flags & PLAYER_WAIT_FOR_INPUT) &&
        !player_input_active(player->task.parent)) {
        player->motion = ACTION_IDLE_LONG;
        return;
    }
    if (player_stage_cleared(player)) {
        player_stage_finish(player);
        return;
    }
    if (player_should_defeat(player)) {
        if (player->defeated) {
            player_defeat(player, ACTION_DEFEAT);
        } else {
            player_defeat(player, ACTION_TIME_UP);
        }
        return;
    }
    if (player_target_cleared(player)) {
        player_stage_finish(player);
        return;
    }

    ground = player_ground_state(player);
    hit = check_player_hit(player, &slot, &strength, 1);
    handler = player_resume_hits[hit];
    handled = 0;
    if (handler && !player->follow_turn_locked) {
        handled = handler(player, slot, strength);
    }
    player->follow_turn_locked = 0;
    if (handled) {
        return;
    }

    if (count_player_attackers(player) >= KNOCKDOWN_ATTACKERS) {
        player_knockdown(player, slot, strength);
        return;
    }

    if (player->quick_turn_timer > 0) {
        player->quick_turn_timer--;
        if (!player->quick_turn_timer) {
            score_turn(player);
        }
    }
    if (try_player_spray(player)) {
        start_player_graffiti(player);
    } else {
        move = player_resume_moves[ground];
        if (move) {
            move(player);
        }
    }

    if (player->boost_timer) {
        if (player->right_trigger_held &&
            player_stick_length(player->task.parent) > STICK_FULL &&
            ground == CONTACT_GROUND &&
            !has_contact_tag(player->primary_tag, hit_tags_5_31_61)) {
            player->boost_timer--;
        } else {
            player->boost_timer = 0;
        }
    }
    if (player->boost_cooldown) {
        player->boost_cooldown--;
    }
}

void player_brake(Player *player)
{
    float speed = player->speed, next;
    player->speed = player->acceleration + speed;
    next = player->speed;
    if ((next <= 0 && speed > 0) || (next >= 0 && speed < 0)) {
        player->speed = 0;
        player->acceleration = 0;
    }
}
