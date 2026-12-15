#include "sound/playback.h"

void select_effect_state(SoundEffect *effect)
{
    int status, repeat, range;
    EffectsTask *effects = (EffectsTask *)find_task(EFFECTS_TASK);
    status = poll_effect_status(effect);
    repeat = effect_can_repeat(effect);
    range = effect_in_range(effect);
    effect->status = status;
    effect->can_repeat = repeat;
    effect->in_range = range;

    if (effect->task_camera_only && effects->source != LISTENER_CAMERA) {
        effect->state = EFFECT_IDLE;
        return;
    }
    if (effect->state == EFFECT_NEW && !range &&
        effect->info->play_limit != -1) {
        effect->state = EFFECT_FINISH;
        return;
    }
    if (effect->finished) {
        effect->state = EFFECT_IDLE;
        return;
    }
    if (effects->disabled != effects->previous_disabled &&
        !effect->ignore_disable && !effect->ignore_source_and_disable) {
        effect->state = EFFECT_SET_DISABLED;
        return;
    }
    if (effects->disabled && status != PORT_PLAYING &&
        !effect->ignore_disable && !effect->ignore_source_and_disable) {
        effect->state = EFFECT_IDLE;
        return;
    }
    if (effects->change && !effect->task_camera_only &&
        !effect->ignore_source_and_disable) {
        effect->state = EFFECT_CHANGE_SOURCE;
        return;
    }
    if (effect->suspended) {
        effect->state = EFFECT_IDLE;
        return;
    }
    if (effects->paused != effects->previous_paused) {
        effect->state = EFFECT_SET_PAUSE;
        return;
    }
    if (effects->paused) {
        effect->state = EFFECT_IDLE;
        return;
    }
    if (repeat) {
        if (range) {
            if (status == PORT_PLAYING) {
                effect->state = EFFECT_MIX;
            } else if (status == PORT_READY) {
                effect->state = EFFECT_START;
            } else {
                effect->state = EFFECT_ACQUIRE_PORT;
            }
        } else {
            effect->state = EFFECT_IDLE;
        }
    } else if (status == PORT_PLAYING) {
        if (range) {
            effect->state = EFFECT_MIX;
        } else {
            effect->state = EFFECT_STOP;
        }
    } else {
        effect->state = EFFECT_FINISH;
    }
}
