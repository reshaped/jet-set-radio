#include "task/stage.h"
#include "event/demo_replay.h"
#include "camera/view_commands.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

#ifdef NONMATCHING
static void update_player_view_cb(Task *task)
{
    update_player_view((PlayerView *)task);
}
static void draw_player_view_cb(Task *task)
{
    draw_player_view((PlayerView *)task);
}
static void init_player_view_cb(Task *task, void *arg)
{
    init_player_view((PlayerView *)task, (int)(intptr_t)arg);
}
static void free_player_view_cb(Task *task)
{
    free_player_view((PlayerView *)task);
}

int is_player_view_task(const Task *task)
{
    return task && task->draw == draw_player_view_cb;
}
#endif

PlayerView *create_player_view(Player *player, int active)
{
    if (active) {
#ifdef NONMATCHING
        return (PlayerView *)create_camera_task_with_arg(
            &player->task, update_player_view_cb, draw_player_view_cb,
            init_player_view_cb, free_player_view_cb, sizeof(PlayerView),
            (void *)(intptr_t)active);
#else
        return (PlayerView *)create_camera_task_with_arg(
            &player->task, (TaskCallback)update_player_view,
            (TaskCallback)draw_player_view, (TaskInit)init_player_view,
            (TaskCallback)free_player_view, sizeof(PlayerView), (void *)active);
#endif
    }
#ifdef NONMATCHING
    {
        int id = find_free_task_id(VIEW_INACTIVE_FIRST, VIEW_INACTIVE_LAST);
        if (id < 0) {
            return 0;
        }
        return (PlayerView *)create_task_with_arg(
            &player->task, update_player_view_cb, 0, init_player_view_cb, 0,
            sizeof(PlayerView), id, (void *)(intptr_t)active, 0);
    }
#else
    return (PlayerView *)create_task_with_arg(
        &player->task, (TaskCallback)update_player_view, 0,
        (TaskInit)init_player_view, 0, sizeof(PlayerView),
        find_free_task_id(VIEW_INACTIVE_FIRST, VIEW_INACTIVE_LAST),
        (void *)active, 0);
#endif
}

void set_player_view(ViewParams *params)
{
    PlayerView *view = (PlayerView *)find_task(TASK_CAMERA);
    Player *player;

    if (view) {
        view->desired_position.x = params->position.x;
        view->desired_position.y = params->position.y;
        view->desired_position.z = params->position.z;
        /* @bug the target's y and z start from position.x, not position.y and
         * position.z */
        view->desired_target.x = params->position.x + params->direction.x;
        view->desired_target.y = params->position.x + params->direction.y;
        view->desired_target.z = params->position.x + params->direction.z;
        view->position = view->desired_position;
        view->target = view->desired_target;
        view->angle = game_angle(-params->direction.x, -params->direction.z);
        view->fov = params->angle;
        view->roll = params->roll;
        view->mode = VIEW_MODE_ALIGNED;
        player = (Player *)find_task(TASK_PLAYER);
        if (player) {
            player->reset_view = 0;
        }
#ifndef NONMATCHING
    } else {
        for (;;) {
        }
#endif
    }
}

void init_player_view(PlayerView *view, int active)
{
    Player *player;
    if (attract_playback) {
        DemoReplay *replay = (DemoReplay *)find_task(TASK_DEMO_REPLAY);
#ifdef NONMATCHING
        if (replay && replay->entry) {
#else
        if (replay) {
#endif
            /* update_player_view steps to the next key when elapsed reaches a
             * key's frame. the list must end in a key that elapsed never
             * reaches */
            view->keys = replay->entry->play.keys;
        } else {
            view->keys = 0;
        }
    } else {
        view->keys = 0;
    }

    view->active = active;
    if (view->active) {
        view->ground = create_segment(view->task.id);
        view->sight = create_segment(view->task.id);
        view->path = create_segment(view->task.id);
        view->probe = create_segment(view->task.id);
    } else {
        view->ground = 0;
        view->sight = 0;
        view->path = 0;
        view->probe = 0;
    }
    reset_player_view(view);
    view->stage_mode = stage_view_mode();
    player = (Player *)view->task.parent;
    if (player) {
        view->mode = VIEW_MODE_RESET;
        player->stage_view = 0;
        if (view->stage_mode >= 0 && (player->flags & PLAYER_WAIT_FOR_INTRO)) {
            view->mode = VIEW_MODE_STAGE;
            view->stage_position = stage_camera_origin();
            view->stage_target = stage_camera_target();
            player->stage_view = 1;
        }
    }
}

void free_player_view(PlayerView *view)
{
    if (view->active) {
        free_segment(view->ground);
        free_segment(view->sight);
        free_segment(view->path);
        free_segment(view->probe);
    }
}
