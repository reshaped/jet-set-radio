#include "sound/playback.h"

#define EFFECT(task) ((SoundEffect *)(task))

void update_effect(Task *task)
{
    select_effect_state(EFFECT(task));
    check_effects_task(EFFECT(task));
    switch (EFFECT(task)->state) {
    case EFFECT_IDLE:
        break;
    case EFFECT_SET_DISABLED:
        apply_effect_disabled(EFFECT(task));
        break;
    case EFFECT_CHANGE_SOURCE:
        change_effect_source(EFFECT(task));
        break;
    case EFFECT_SET_PAUSE:
        pause_effect(EFFECT(task));
        break;
    case EFFECT_ACQUIRE_PORT:
        acquire_effect_port(EFFECT(task));
        break;
    case EFFECT_START:
        mix_effect(EFFECT(task));
        start_effect_playback(EFFECT(task));
        break;
    case EFFECT_MIX:
        mix_effect(EFFECT(task));
        break;
    case EFFECT_STOP:
        stop_effect(EFFECT(task));
        break;
    case EFFECT_FINISH:
        finish_effect(EFFECT(task));
        break;
    }
    queue_effect(EFFECT(task));
}

void draw_effect(Task *task)
{
}

void init_effect(Task *task)
{
}

void destroy_effect(Task *task)
{
    EFFECT(task)->state = EFFECT_FINISH;
    queue_effect(EFFECT(task));
    stop_effect(EFFECT(task));
}
