#include "motion/stack.h"

DEFINE_MOTION_FRAME(overlay_frame, AnimatedEnemy, overlay_frame)

static inline void step_enemy_animation(AnimatedEnemy *enemy)
{
    Motion *motion;

    if (enemy->owner->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (enemy->animation != enemy->previous_animation) {
        enemy->started = 0;
        enemy->previous_animation = enemy->animation;
        enemy->overlay = 0;
        enemy->frame = enemy->blend_frame = enemy->overlay_frame = 0;
        enemy->blend = 0;
        enemy->overlay = 0;
        enemy->effect_motion = 0;
    }
    ANIMATION_STEPS[enemy->animation](&enemy->task);
    if (enemy->blend) {
#ifdef __MWERKS__
        push_motion(enemy->blend);
        mix_call()(enemy->model, OUTPUT_POSE(enemy), 0, INPUT_MOTION(enemy),
                   enemy->frame, enemy->blend_frame, enemy->weight);
        pop_motion();
#else
        bake_mix(enemy->model, OUTPUT_POSE(enemy), 0, INPUT_MOTION(enemy),
                 enemy->frame, enemy->blend, enemy->blend_frame, enemy->weight);
#endif
    } else {
        copy_motion_frame(enemy->model, OUTPUT_POSE(enemy), 0,
                          INPUT_MOTION(enemy), enemy->frame);
    }
    if (enemy->overlay) {
        motion = OUTPUT_POSE(enemy);
#ifdef __MWERKS__
        push_motion(enemy->overlay);
        layer_call()(enemy->model, motion, 0, motion, 0, overlay_frame(enemy));
        pop_motion();
#else
        bake_layers(enemy->model, motion, 0, motion, 0, enemy->overlay,
                    enemy->overlay_frame);
#endif
    }
    LAST_POSITION(enemy) = enemy->owner->position;
}
