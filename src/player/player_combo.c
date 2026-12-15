#include "event/attract.h"
#include "hud/tricks.h"
#include "player/player.h"
#include "hud/trick_display.h"

#pragma opt_common_subs off

void reset_player_combo(Player *player)
{
    if (attract_playback) {
        return;
    }
    if (player->flags & PLAYER_HIDE_SCORE) {
        return;
    }

    player->combo = 0;
    player->combo_distance = 0.0F;
    clear_trick_names(player);
}

void clear_trick_names(Player *player)
{
    int i;

    if (attract_playback) {
        return;
    }
    if (player->flags & PLAYER_HIDE_SCORE) {
        return;
    }

    for (i = TASK_TRICK_NAME_FIRST; i <= TASK_TRICK_NAME_LAST; ++i) {
        Task *task = find_task(i);
        if (task) {
            delete_task(task);
        }
    }
}

void finish_player_combo(Player *player)
{
    Task *parent;
    int points, id;

    if (attract_playback) {
        return;
    }
    if (player->flags & PLAYER_HIDE_SCORE) {
        return;
    }

    parent = find_task(TASK_HUD_ROOT);
    if (player->combo >= TRICK_BONUS_COUNT) {
        points = combo_bonus[TRICK_BONUS_COUNT - 1];
    } else {
        points = combo_bonus[player->combo];
    }
    /* finish_trick_score credits the bonus when the score task ends. a combo
     * that finds no free score ID, or no HUD root, earns none */
    if (points) {
        int first = TASK_TRICK_SCORE_FIRST;
        id = find_free_task_id(first, TASK_TRICK_SCORE_LAST);
        if (id >= 0 && parent) {
            int multiplier = 1;
            create_task_with_arg(
                parent, (TaskCallback)update_trick_score,
                (TaskCallback)draw_trick_score, (TaskInit)init_trick_score,
                (TaskCallback)finish_trick_score, sizeof(TrickScore), id,
                (void *)((multiplier << 16) | points), 0);
        }

        id = find_free_task_id(TASK_TRICK_SCORE_FIRST, TASK_TRICK_SCORE_LAST);
        if (id >= 0 && parent) {
            create_task_with_arg(
                parent, (TaskCallback)update_trick_count,
                (TaskCallback)draw_trick_count, (TaskInit)init_trick_count, 0,
                sizeof(TrickCount), id, (void *)player->combo, 0);
        }
    }
    reset_player_combo(player);
}
