#include "object/stage_play.h"
#include "stages/group.h"
#include "player/player_hits.h"
#include "player/player_sound.h"
#include "task/stage.h"
#include "player/player.h"

void player_defeated(Player *player);
void player_target_finished(Player *player);
void player_finish_motion(Player *player);

int player_should_defeat(Player *player)
{
    if (player->flags & PLAYER_SECONDARY) {
        return 0;
    }
    if (find_task(TASK_PAUSE_MENU)) {
        return 0;
    }
    if (time_up_requested() || stage_failure_requested() || player->defeated) {
        return 1;
    }
    return 0;
}

void player_defeat(Player *player, int motion)
{
    Task *hud;
    player->state = PLAYER_STATE_FINISH;
    player->motion = motion;
    player->update = player_defeated;
    player->overlay_locked = 1;
    player->spraying = 0;
    player_defeated(player);
    player->hit_timer = 0;
    hud = find_task(TASK_HUD_ROOT);
    if (hud) {
        delete_task(hud);
    }
    delete_stage_group();
    if (time_up_requested()) {
        set_play_step(PLAY_TIME_UP);
    } else {
        set_play_step(PLAY_STAGE_FAILED);
    }
}

void player_target_finish(Player *player)
{
    player->state = PLAYER_STATE_FINISH;
    player->motion = ACTION_TIME_UP;
    player_voice_10(player);
    player->update = player_target_finished;
}

void player_defeated(Player *player)
{
    player->view_action = PLAYER_VIEW_DEFEAT;
    player->aux_motion = AUX_HURT;
}

void player_target_finished(Player *player)
{
    player->aux_motion = AUX_HURT;
}

void player_stage_finish(Player *player)
{
    Vec3 *position;
    Angles *rotation;
    Task *hud;
    player->state = PLAYER_STATE_STAGE_CLEAR;
    position = get_stage_position();
    rotation = get_stage_rotation();
    player->position.x = position->x;
    player->position.y = position->y;
    player->position.z = position->z;
    player->angle_x = rotation->x;
    player->angle = rotation->y;
    player->angle_z = rotation->z;
    player->body_angles.x = rotation->x;
    player->body_angles.y = rotation->y;
    player->body_angles.z = rotation->z;
    player->motion = ACTION_STAGE_CLEAR;
    player->update = player_finish_motion;
    player->overlay_locked = 1;
    player->spraying = 0;
    player->hit_timer = 0;
    hud = find_task(TASK_HUD_ROOT);
    if (hud) {
        delete_task(hud);
    }
    if (timed_clear_requested()) {
        set_play_step(PLAY_TIMED_CLEAR);
    } else {
        set_play_step(PLAY_STAGE_CLEAR);
    }
}

int player_stage_ending(Player *player)
{
    if (player->flags & PLAYER_SECONDARY) {
        return 0;
    }
    if (stage_clear_requested() || timed_clear_requested() ||
        target_clear_requested()) {
        return 1;
    }
    return 0;
}

int player_stage_cleared(Player *player)
{
    if (player->flags & PLAYER_SECONDARY) {
        return 0;
    }
    if (stage_clear_requested() || timed_clear_requested()) {
        return 1;
    }
    return 0;
}

int player_target_cleared(Player *player)
{
    if (player->flags & PLAYER_SECONDARY) {
        return 0;
    }
    if (target_clear_requested()) {
        return 1;
    }
    return 0;
}

void player_stage_finished(Player *player)
{
    player->aux_motion = AUX_STAGE_CLEAR;
    player->view_action = PLAYER_VIEW_FINISH;
}

void player_finish_motion(Player *player)
{
    player->view_action = PLAYER_VIEW_FINISH;
    player->aux_motion = AUX_STAGE_CLEAR;
    if (player->motion_done) {
        player->update = player_stage_finished;
        player->finish_motion_done = 1;
    }
}
