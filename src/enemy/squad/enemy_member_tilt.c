#include "enemy/squad/enemy_member.h"
#include "motion/add.h"

#pragma opt_propagation off
#include "enemy/enemy_pitch.h"

void tilt_enemy_member(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Motion *tilt = m->motions[MEMBER_CLIP_TILT];
    int pitch = m->point.rotation.x;
    float frame;

    if (!tilt || tilt == UNUSED_MOTION) {
        return;
    }
    if (!pitch) {
        return;
    }
    frame = enemy_pitch_frame(pitch);
    bake_additive(m->model, m->motion, 0, m->motion, 0, tilt, frame);
}
