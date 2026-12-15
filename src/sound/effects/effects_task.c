#include "sound/effects.h"

void update_effects_task(EffectsTask *task)
{
    update_effects(task);
    update_effects_disabled(task);
    update_effect_level(task);
    update_effects_paused(task);
    finish_effects_update(task);
}

void draw_effects_task(EffectsTask *task)
{
}

void init_effects_task(EffectsTask *task)
{
    task->shot_banks[0] = -1;
    task->shot_banks[1] = -1;
    task->shot_banks[2] = -1;
    task->shot_banks[3] = -1;
    task->shot_banks[4] = -1;
    task->shot_banks[5] = -1;
    task->shot_banks[6] = -1;
    task->midi_banks[0] = -1;
    task->midi_banks[1] = -1;
    task->midi_banks[2] = -1;
    set_effect_level(0);
}

void destroy_effects_task(EffectsTask *task)
{
}
