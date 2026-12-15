#include "enemy/squad/enemy_member.h"
#include "enemy/squad/member_action_sound.h"

void squad_jump_air(Task *task)
{
    EnemyMember *m = MEMBER(task);

    move_airborne_member(task);
    check_member_contact(task);
    if ((m->point.flags & ENEMY_PLAYER_CONTACT) && try_member_grab(task, 0)) {
        return;
    }
    if (!(m->point.flags & ENEMY_AIRBORNE)) {
        m->state = MEMBER_FALL;
        m->point.rotation.x = 0;
        m->animation = MEMBER_ANIM_START_GRAB;
        m->point.speed = 0;
        m->point.flags |= MEMBER_ATTACHED;
        if (!m->sound) {
            SoundEffect *sound;
            PLAY_MEMBER_SOUND(task, ENEMY_CUE_AIRBORNE, sound);
            m->sound = sound;
        }
    }
}
