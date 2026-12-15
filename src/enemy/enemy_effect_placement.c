#include "collision/contact.h"
#include "motion/angles.h"
#include "enemy/enemy_shared_effect.h"

/* a code for play_enemy_sound: sample 0x11 of BANK_ENEMY_MIDI */
#define BEAM_PLACE_SOUND 0xffff0011

void place_enemy_effect(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    if (e->line_hit) {
        SegmentHit *hit = e->line_hit->data;
        e->position = hit->point;
        e->rotation.x = ANGLE_QUARTER_TURN;
        e->rotation.y = e->rotation.z = 0;
        aim_toward_vector(&e->rotation, &hit->plane.normal, ANGLE_HALF_TURN);
        e->state = BEAM_ANIMATE;
        e->flags &= ~BEAM_HIDDEN;
        if (!e->sound) {
            e->sound = play_enemy_sound(task, &e->position, BEAM_PLACE_SOUND);
        }
    } else {
        e->state = BEAM_FINISH;
    }
}
