#include "enemy/squad/enemy_member.h"
#include "enemy/squad/member_action_sound.h"

void squad_jump_start(Task *task)
{
    EnemyMember *m = MEMBER(task);

    start_member_jump(task);
    m->animation = MEMBER_ANIM_JUMP;
    m->state = MEMBER_AIRBORNE;
    move_airborne_member(task);
    if (!m->sound) {
        SoundEffect *sound;
        PLAY_MEMBER_SOUND(task, ENEMY_CUE_ATTACK, sound);
        m->sound = sound;
    }
}
