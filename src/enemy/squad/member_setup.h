#ifndef JGR_MEMBER_SETUP_H
#define JGR_MEMBER_SETUP_H

#include "motion/angles.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_member.h"
#include "enemy/squad/relay.h"
#include "draw/matrix.h"
#include "sound/effect_ids.h"

void init_riot_police_member(Task *);
void init_riot_police_member_wide(Task *);
void init_killer_member(Task *);

extern Vec3 *riot_police_formations[], *riot_police_wide_formations[],
    *killer_formations[];
extern EnemyMovement riot_police_movement, riot_police_wide_movement,
    killer_movement;
extern EnemyTiming riot_police_timing, killer_timing;

/* the wide squad's SquadCycle timing. a pass down the chain starts every
 * interval + 1 ticks. it signals a member every wait_ticks + 1 ticks */
extern RelayTiming riot_police_wide_timing;

/* give task a SquadTask, an EnemyAttack and enemy->count members, each
 * placed at its offset in formation[enemy->count - 1]. each member is a
 * task of size bytes with init, update_enemy_member, draw and
 * destroy_enemy_member. enemy->count must be at least 1 */
static inline void
setup_formation_with_draw(Task *task, EnemyMovement *movement,
                          EnemyTiming *timing, Vec3 **formation,
                          TaskCallback init, unsigned size, TaskCallback draw)
{
    EnemyTask *enemy = (EnemyTask *)task;
    EnemyMember *member;
    ChainPoint *previous = 0;
    unsigned i;
    EnemyAttack *attack;
    SquadTask *squad;
    unsigned offset;

    squad = SQUAD(create_task(task, update_enemy_squad, 0, init_enemy_squad,
                              destroy_enemy_squad, sizeof(SquadTask),
                              allocate_effect_id(), 0));
    attack = (EnemyAttack *)create_task(
        task, update_squad_attack, 0, init_squad_attack, destroy_squad_attack,
        sizeof(EnemyAttack), allocate_effect_id(), 0);
    squad->enemy = enemy;
    squad->movement = movement;
    attack->enemy = enemy;
    attack->timing = timing;
    /* timing is the kind's shared record. each caller pairs it with one
     * movement, so every squad of the kind stores the same pointer */
    attack->timing->movement_interval = &squad->movement->interval;
    enemy->formation = formation[enemy->count - 1];
    enemy->chain = 0;
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    /* offset is member i's byte offset into enemy->formation */
    i = 0;
    offset = i << 1;
    offset = (offset + i) << 2;
    while (i < (unsigned)enemy->count) {
        member = MEMBER(create_task(task, update_enemy_member, draw, init,
                                    destroy_enemy_member, size,
                                    allocate_effect_id(), 0));
        member->group = squad;
        member->point.next = 0;
        if (!i) {
            enemy->chain = &member->point;
        }
        if (previous) {
            previous->next = &member->point;
        }
        previous = &member->point;
        previous->index = i;
        transform_point((Vec3 *)((char *)enemy->formation + offset),
                        &previous->position);
        previous->goal.x = member->next_position.x = previous->position.x;
        previous->goal.y = member->next_position.y = previous->position.y;
        previous->goal.z = member->next_position.z = previous->position.z;
        njMemCopy(&previous->rotation, &enemy->rotation, sizeof(Angles));
        offset += sizeof(Vec3);
        ++i;
    }
    njPopMatrixEx();
}

#endif
