#include "enemy/onishima/onishima.h"
#include "motion/add.h"

#pragma opt_propagation off
#include "enemy/enemy_pitch.h"

void tilt_onishima(Task *task)
{
    Onishima *m = ONISHIMA(task);
    Motion *tilt = onishima_motions[ONISHIMA_CLIP_TILT];
    int pitch = m->owner->rotation.x;
    float frame;

    if (!pitch) {
        return;
    }
    frame = enemy_pitch_frame(pitch);
    bake_additive(m->model, m->motion, 0, m->motion, 0, tilt, frame);
}
