#pragma opt_propagation off
#include "enemy/turban/turban.h"
#include "motion/angles.h"
#include "motion/add.h"
#include "enemy/enemy_pitch.h"

void tilt_turban(Turban *enemy)
{
    Motion *motion = turban_motions[TURBAN_CLIP_TILT];
    int angle = enemy->owner->rotation.x;
    float frame;
    if (!angle) {
        return;
    }
    frame = enemy_pitch_frame(angle);
    bake_additive(enemy->model, enemy->pose, 0, enemy->pose, 0.0F, motion,
                  frame);
}
