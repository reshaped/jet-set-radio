#include "player/player_sound.h"

void update_player_sound(PlayerSound *task)
{
    if (task->effect) {
        if (task->effect->finished) {
            delete_task(&task->task);
        } else {
            position_effect(task->effect,
                            &((Player *)task->task.parent)->effect_position);
        }
    } else {
        delete_task_reparent_child(&task->task);
    }
}

void update_player_voice(PlayerSound *task)
{
    if (task->effect) {
        if (task->effect->finished) {
            delete_task(&task->task);
        } else {
            position_effect(task->effect,
                            &((Player *)task->task.parent)->voice_position);
        }
    } else {
        delete_task_reparent_child(&task->task);
    }
}

void update_grind_loop(PlayerSound *task)
{
    Player *player = (Player *)task->task.parent;

    if (task->effect) {
        if (!task->effect->finished) {
            position_effect(task->effect, &player->voice_position);
        }
    } else {
        delete_task_reparent_child(&task->task);
    }
}

void update_spray_loop(PlayerSound *task)
{
    Player *player = (Player *)task->task.parent;

    if (task->effect) {
        if (!task->effect->finished) {
            position_effect(task->effect, &player->voice_position);
        }
    } else {
        delete_task_reparent_child(&task->task);
    }
}

void update_stage_shot(PlayerSound *task)
{
    if (task->effect) {
        if (task->effect->finished) {
            delete_task(&task->task);
        } else {
            position_effect(task->effect,
                            &((Player *)task->task.parent)->effect_position);
        }
    } else {
        delete_task_reparent_child(&task->task);
    }
}
