/* player->trigger points at the current step of a list that a TRIGGER_END
 * step ends. each step is a TriggerStep, which holds two lists of volumes.
 * the skater passes a step by making the move its type names. the move
 * counts only inside one of the step's volumes. passing the step before
 * TRIGGER_END writes TRIGGER_SUCCESS to *trigger_result. a position inside
 * one of the current step's fail volumes writes TRIGGER_FAILURE */
#include "player/player.h"
#include "collision/volume.h"

enum {
    TRIGGER_GRIND_DISTANCE,
    TRIGGER_GRIND_TIME,
    TRIGGER_AIR_DISTANCE,
    TRIGGER_AIR_TIME,
    TRIGGER_AIR_TRICK,
    TRIGGER_GRAFFITI,
    TRIGGER_QUICK_TURN,
    TRIGGER_JUMP,
    TRIGGER_GROUND,
    TRIGGER_END
};
enum { TRIGGER_SUCCESS = 1, TRIGGER_FAILURE = 2 };

void fail_player_trigger(Player *player);

void advance_player_trigger(Player *player)
{
    if (player->trigger) {
        player->trigger = player->trigger + 1;
        player->trigger_distance = 0;
        player->trigger_time = 0;
        if ((*player->trigger)->type == TRIGGER_END && player->trigger_result) {
            *player->trigger_result = TRIGGER_SUCCESS;
        }
    }
}

void skip_player_trigger(Player *player)
{
    if (player->trigger) {
        player->trigger = player->trigger + 1;
        player->trigger_distance = 0;
        player->trigger_time = 0;
    }
}

void check_trigger_failure(Player *player)
{
    if (player->trigger &&
        in_fail_volumes(&player->position, *player->trigger)) {
        if (player->trigger_result) {
            *player->trigger_result = TRIGGER_FAILURE;
        }
    }
}

#pragma opt_common_subs off
void update_player_grind_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        switch ((*player->trigger)->type) {
        case TRIGGER_GRIND_DISTANCE:
            player->trigger_distance += player->speed;
            if (player->trigger_distance >= (*player->trigger)->distance) {
                advance_player_trigger(player);
            }
            break;
        case TRIGGER_GRIND_TIME:
            /* @bug nothing adds to trigger_time, which passing or skipping
             * a step sets to 0. a later step with a time above 0 never
             * passes */
            if (player->trigger_time >= (*player->trigger)->time) {
                advance_player_trigger(player);
            }
            break;
        }
    }
}

void update_player_air_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        switch ((*player->trigger)->type) {
        case TRIGGER_AIR_DISTANCE:
            player->trigger_distance += player->speed;
            if (player->trigger_distance >= (*player->trigger)->distance) {
                advance_player_trigger(player);
            }
            break;
        case TRIGGER_AIR_TIME:
            /* @bug as in update_player_grind_trigger, nothing adds to
             * trigger_time, and a later step with a time above 0 never
             * passes */
            if (player->trigger_time >= (*player->trigger)->time) {
                advance_player_trigger(player);
            }
            break;
        }
    }
}

void check_player_graffiti_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        if ((*player->trigger)->type == TRIGGER_GRAFFITI) {
            advance_player_trigger(player);
        }
    }
}

void skip_player_graffiti_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        if ((*player->trigger)->type == TRIGGER_GRAFFITI) {
            skip_player_trigger(player);
        }
    }
}

void check_trigger_success(Player *player)
{
    if (player->trigger && (*player->trigger)->type == TRIGGER_END &&
        player->trigger_result) {
        *player->trigger_result = TRIGGER_SUCCESS;
    }
}

void check_player_quick_turn_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        if ((*player->trigger)->type == TRIGGER_QUICK_TURN) {
            advance_player_trigger(player);
        }
    }
}

void check_player_jump_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        switch ((*player->trigger)->type) {
        case TRIGGER_AIR_TRICK:
            if (player->air_trick_active) {
                advance_player_trigger(player);
            } else {
                fail_player_trigger(player);
            }
            break;
        case TRIGGER_JUMP:
            advance_player_trigger(player);
            break;
        }
    }
}

void check_player_ground_trigger(Player *player)
{
    if (player->trigger &&
        in_step_volumes(&player->position, *player->trigger)) {
        if ((*player->trigger)->type == TRIGGER_GROUND) {
            advance_player_trigger(player);
        }
    }
}

void fail_player_trigger(Player *player)
{
    if (player->trigger_result) {
        *player->trigger_result = TRIGGER_FAILURE;
    }
}
