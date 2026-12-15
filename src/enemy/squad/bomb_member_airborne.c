#include "motion/vector.h"
#include "enemy/squad/bomb_member.h"
#include "enemy/squad/member_action_sound.h"
#include "enemy/enemy_impact.h"

/* a landing this close to the skater, in decimetres, sets off the blast */
#define BLAST_RANGE 15.0F

void bomb_member_airborne(Task *task)
{
    EnemyMember *m = MEMBER(task);

    if (m->group->enemy->type == ENEMY_BOMBER_ALT) {
        squad_jump_air(task);
        return;
    }
    move_airborne_member(task);
    check_member_contact(task);
    if (m->point.flags & ENEMY_AIRBORNE) {
        return;
    }
    if ((m->point.flags & ENEMY_PLAYER_CONTACT) ||
        njDistanceP2P(&PLAYER_POSITION(m->group), &m->point.position) <=
            BLAST_RANGE) {
        m->state = BOMB_IDLE;
        m->animation = BOMB_ANIM_EXTRA;
        register_bomb_member_segment(task);
        create_enemy_impact_effect(&m->point.position, IMPACT_COMMON);
        /* only an ENEMY_BOMBER_ALT member has pulses, and it never gets here */
        if (BOMB_MEMBER(task)->pulses[0]) {
            delete_task(BOMB_MEMBER(task)->pulses[0]);
#if defined(JGR_EU) || defined(JGR_JP)
            BOMB_MEMBER(task)->pulses[0] = 0;
#endif
            delete_task(BOMB_MEMBER(task)->pulses[1]);
#if defined(JGR_EU) || defined(JGR_JP)
            BOMB_MEMBER(task)->pulses[1] = 0;
#endif
        }
    } else {
        m->state = MEMBER_FALL;
        m->point.rotation.x = 0;
        m->animation = MEMBER_ANIM_START_GRAB;
        m->point.speed = 0;
        m->point.flags |= MEMBER_ATTACHED;
        if (!m->sound) {
            SoundEffect *sound;
            PLAY_MEMBER_SOUND(task, ENEMY_CUE_ATTACK, sound);
            m->sound = sound;
        }
    }
}
