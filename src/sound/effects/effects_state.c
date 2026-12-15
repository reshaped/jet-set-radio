#include "task/queue.h"
#include "sound/effects.h"

void update_effects_disabled(EffectsTask *task)
{
    task->previous_disabled = task->disabled;
    task->disabled = queue_disabled;
}

void update_effect_level(EffectsTask *task)
{
    /* a setting outside 0 to 5 matches no case. set_effect_level then gets
     * task's address as the level, since the original passes the register
     * that still holds task */
    int level = (int)task;
    task->previous_setting = task->setting;
    task->setting = effect_setting;
    switch (task->setting) {
    case 0:
        level = 0;
        break;
    case 1:
        level = 40;
        break;
    case 2:
        level = 50;
        break;
    case 3:
        level = 60;
        break;
    case 4:
        level = 80;
        break;
    case 5:
        level = 100;
        break;
    }
    set_effect_level(level);
}

void update_effects_paused(EffectsTask *task)
{
    task->previous_paused = task->paused;
    task->paused = queue_paused;
}

void finish_effects_update(EffectsTask *task)
{
}
