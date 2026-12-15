#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "player/player.h"
#include "draw/matrix.h"
#include "enemy/squad/enemy_member.h"
#include "system/member_offset.h"

#define PLAYER_OF(group_ptr) ((group_ptr)->enemy->player)
#define TARGET(m) PLAYER_OF((m)->group)
#define GROUP_AT(m, offset) (*(SquadTask **)((char *)(m) + (offset)))

/* a grab ends once the skater has carried the member past this distance */
#define GRAB_DISTANCE 200

/* a member a grab lets go starts its hit with this vertical_speed.
 * member_action_hit_forward and member_action_hit_reverse add it to
 * next_position */
#define RELEASE_VERTICAL_SPEED 0.1F

/* player->probes[i]. CodeWarrior's arm spells out i * sizeof(Vec3) for
 * the original's bytes */
#ifdef __MWERKS__
#define PROBE_AT(player, i)                                                    \
    (*(Vec3 *)((char *)(player)->probes + ((((i) << 1) + (unsigned)(i)) << 2)))
#else
#define PROBE_AT(player, i) ((player)->probes[i])
#endif

#pragma opt_propagation off
#pragma opt_common_subs off
void hold_player_grab(Task *task)
{
    EnemyMember *m = MEMBER(task);
    Vec3 delta = m->point.position;
    Angles angles;
    Vec3 offset;
    Task **slots;
    float z_squared;
    unsigned i;
    int group_offset;

    group_offset = MEMBER_OFFSET(EnemyMember, group);
    i = m->grab_slot;
    m->point.position = PROBE_AT(PLAYER_OF(GROUP_AT(m, group_offset)), i);
    if (m->animation == MEMBER_ANIM_ENTER_ACTION) {
        m->point.position.x =
            (1 - m->weight) * m->point.position.x + m->weight * delta.x;
        m->point.position.y =
            (1 - m->weight) * m->point.position.y + m->weight * delta.y;
        m->point.position.z =
            (1 - m->weight) * m->point.position.z + m->weight * delta.z;
    } else {
        njMemCopy(&angles, &m->point.rotation, sizeof(Angles));
        delta.x = m->point.position.x - delta.x;
        delta.y = m->point.position.y - delta.y;
        delta.z = m->point.position.z - delta.z;
        z_squared = delta.z * delta.z;
        m->grab_distance +=
            game_sqrt(delta.x * delta.x + delta.y * delta.y + z_squared);
        aim_toward_vector(&angles, &delta, 0x38e);
        m->point.rotation.y = angles.y;

        if (m->previous_player_state != PLAYER_STATE_AIR &&
            TARGET(m)->state == PLAYER_STATE_AIR) {
            --m->air_entries_left;
        }
        m->previous_player_state = TARGET(m)->state;

        if (m->grab_distance > GRAB_DISTANCE ||
            TARGET(m)->state == PLAYER_STATE_RECOVERY ||
            !enemy_can_target_player() ||
            (m->point.flags & ENEMY_STOP_REQUEST) || m->air_entries_left <= 0 ||
            resolve_member_grab_obstacle(task)) {
            m->next_position = m->point.position;
            njPushMatrixEx();
            njUnitMatrix(0);
            if (m->grab_slot == 0) {
                rotate_y(m->point.rotation.y + m->turn_angle + ANGLE_HALF_TURN);
                transform_point(&m->turn_offsets[0], &offset);
                m->state = MEMBER_HIT_REVERSE;
            } else {
                rotate_y(m->point.rotation.y + ANGLE_HALF_TURN);
                transform_point(&m->turn_offsets[1], &offset);
                m->state = MEMBER_HIT_FORWARD;
            }
            njPopMatrixEx();
            njAddVector(&m->next_position, &offset);

            slots = TARGET(m)->attackers;
            slots[m->grab_slot] = 0;
            m->grab_slot = -1;
            m->point.flags |= MEMBER_RECOVERING;
            m->point.flags &= ~(MEMBER_GRABBING | ENEMY_PLAYER_CONTACT |
                                ENEMY_ATTACK_REQUEST);
            m->vertical_speed = RELEASE_VERTICAL_SPEED;
            m->saved_yaw = m->point.rotation.y;
        }
    }
}
