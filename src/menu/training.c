#include "timing.h"
#include "object/area_spawns.h"
#include "game.h"
#include "menu/training.h"
#include "object/area_message.h"
#include "stages/stage_targets.h"

#pragma opt_common_subs off
void ensure_training_task(void)
{
    Task *parent;

    if (!find_task(TASK_TRAINING)) {
        parent = find_task(TASK_HUD_ROOT);
        if (parent) {
            create_task(parent, update_training, 0, 0, 0, sizeof(Training),
                        TASK_TRAINING, 0);
        }
    }
}

#pragma opt_common_subs reset
void delete_training_task(void)
{
    Task *training = find_task(TASK_TRAINING);
    if (training) {
        delete_task(training);
    }
}

TrainingObjective *training_objectives(void)
{
    TrainingObjective **list = stage_objectives_by_language();
    return list ? list[language] : 0;
}

void hold_training_objective(TrainingObjective *entry)
{
    const char *text;
    if (entry && (text = entry->text)) {
        Task *display = find_task(TASK_AREA_MESSAGE);
        if (display) {
            hold_area_message(display, -1, text, language);
        }
    }
}

void clear_training_message(void)
{
    Task *display = find_task(TASK_AREA_MESSAGE);
    if (display) {
        clear_area_message(display);
    }
}

void finish_training_message(TrainingObjective *entry)
{
    const char *text;
    if (entry && (text = entry->text)) {
        Task *display = find_task(TASK_AREA_MESSAGE);
        if (display) {
            area_message(display, -1, text, language);
        }
    }
}

void skip_completed_objectives(TrainingObjective *entries)
{
    if (entries) {
        if (has_collected_spray_can()) {
            entries[16].enabled = 0;
        }
        if (has_completed_target(0)) {
            entries[16].enabled = 0;
            entries[17].enabled = 0;
        }
        if (has_completed_target(1)) {
            entries[16].enabled = 0;
            entries[17].enabled = 0;
            entries[18].enabled = 0;
        }
    }
}

int current_training_objective(void)
{
    int index = -1;
    Training *training = (Training *)find_task(TASK_TRAINING);

    if (training && training->state == TRAINING_ACTIVE) {
        index = training->index;
    }
    return index;
}

void complete_training_objective(void)
{
    Training *training = (Training *)find_task(TASK_TRAINING);
    if (training) {
        training->completed = 1;
    }
}

void init_training_objectives(TrainingObjective *entries)
{
    unsigned i;

    if (entries) {
        for (i = 0; i <= TRAINING_LAST_LESSON; ++i) {
            entries[i].enabled = 1;
        }
        entries[TRAINING_CLOSING_LINE].enabled = -1;
    }
}

void update_training(Task *task)
{
    Training *training = (Training *)task;

    skip_completed_objectives(training->objectives);
    switch (training->state) {
    case TRAINING_START:
        training->objectives = training_objectives();
        if (training->objectives) {
            training->ticks = 0;
            training->index = 0;
            training->completed = 0;
            training->next_message_slot = 0;
            init_training_objectives(training->objectives);
            training->state = TRAINING_WAIT;
        } else {
            training->state = TRAINING_END;
        }
        break;
    case TRAINING_SHOW:
        if (training->objectives[training->index].enabled == -1) {
            finish_training_message(&training->objectives[training->index]);
            training->state = TRAINING_END;
        } else {
            hold_training_objective(&training->objectives[training->index]);
            training->ticks = 0;
            training->state = TRAINING_READ;
            show_training_message(training->next_message_slot++);
        }
        break;
    case TRAINING_READ:
        ++training->ticks;
        if (training->ticks > 3 * GAME_TICKS_PER_SECOND) {
            training->ticks = 0;
            training->state = TRAINING_ACTIVE;
        }
        break;
    case TRAINING_ACTIVE:
        if (training->completed) {
            training->completed = 0;
            training->objectives[training->index].enabled = 0;
            while (!training->objectives[training->index].enabled) {
                ++training->index;
            }
            training->ticks = 0;
            training->state = TRAINING_WAIT;
            clear_training_message();
        }
        break;
    case TRAINING_WAIT:
        ++training->ticks;
        if (training->ticks > 3 * GAME_TICKS_PER_SECOND) {
            training->ticks = 0;
            training->state = TRAINING_SHOW;
        }
        break;
    case TRAINING_END:
        delete_task(task);
        break;
    }
}
