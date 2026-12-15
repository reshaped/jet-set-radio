#include "timing.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/enemy_squad.h"
#include "enemy/enemy_sound.h"
#include "sound/effect_ids.h"
#include "object/route_guide.h"

void init_squad_attack(Task *task)
{
    EnemyAttack *a = (EnemyAttack *)task;

    a->state = ATTACK_PREPARE;
    a->sound = 0;
}

void destroy_squad_attack(Task *task)
{
    free_effect_id(task->id);
}

void update_squad_attack(Task *task)
{
    EnemyAttack *a = (EnemyAttack *)task;

    if (a->sound) {
        if (a->sound->finished) {
            delete_task(&a->sound->task);
            a->sound = 0;
        } else {
            position_effect(a->sound, &a->enemy->position);
        }
    }
    squad_attack_states[a->state](task);
    a->older = a->previous;
    a->previous = PLAYER_POSITION(a);
}

#define ATTACK(t) ((EnemyAttack *)(t))

void squad_attack_prepare(Task *task)
{
    ATTACK(task)->state = ATTACK_WAIT_FOR_TURN;
    ATTACK(task)->ticks = ATTACK(task)->timing->first_wait;
    ATTACK(task)->member = ATTACK(task)->enemy->chain;
    if (ATTACK(task)->sound) {
        delete_task(&ATTACK(task)->sound->task);
        ATTACK(task)->sound = 0;
    }
}

void squad_attack_wait_for_turn(Task *task)
{
    EnemyLink *link;
    ChainPoint *member;

    if (!(ATTACK(task)->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        return;
    }
    link = enemy_lists[ATTACK(task)->enemy->type];
    member = ATTACK(task)->enemy->chain;
    for (; link; link = link->next) {
        if (link->enemy != ATTACK(task)->enemy &&
            (link->enemy->flags & ENEMY_ATTACK_REQUEST)) {
            ATTACK(task)->enemy->flags &= ~ENEMY_ATTACK_REQUEST;
            return;
        }
    }
    while (member) {
        if (member->flags & MEMBER_CAN_ATTACK) {
            break;
        }
        member = member->next;
    }
    ATTACK(task)->state = ATTACK_DISPATCH;
    if (member) {
        if (!ATTACK(task)->sound) {
            ATTACK(task)->sound = play_enemy_cue_sound(
                task, &ATTACK(task)->enemy->position, ATTACK(task)->enemy->type,
                ENEMY_CUE_DISPATCH, 1);
        }
        if (ATTACK(task)->enemy->flags & SQUAD_HEAD_ON) {
            ATTACK(task)->ticks = 1;
        }
    } else {
        ATTACK(task)->ticks = 1;
        ATTACK(task)->member = 0;
    }
}

void squad_attack_dispatch(Task *task)
{
    if (ATTACK(task)->enemy->flags & ENEMY_STOP_REQUEST) {
        ATTACK(task)->state = ATTACK_WAIT_FOR_MEMBERS;
        ATTACK(task)->enemy->flags |= ENEMY_ATTACK_DISPATCHED;
        return;
    }
    if (ATTACK(task)->enemy->distance > ATTACK(task)->timing->range ||
        route_guide_active || player_region < 0 ||
        (ATTACK(task)->enemy->flags & ENEMY_TARGET_SIGNAL)) {
        ATTACK(task)->member = 0;
        ATTACK(task)->ticks = 0;
    } else if (--ATTACK(task)->ticks <= 0) {
        if (ATTACK(task)->enemy->flags & SQUAD_HEAD_ON) {
            ATTACK(task)->ticks = 1;
        } else {
            ATTACK(task)->ticks = ATTACK(task)->timing->interval;
        }
        while (ATTACK(task)->member) {
            if (ATTACK(task)->member->flags & MEMBER_CAN_ATTACK) {
                ATTACK(task)->member->flags |= ENEMY_ATTACK_REQUEST;
                ATTACK(task)->member->aim = predict_squad_target(task);
                ATTACK(task)->member = ATTACK(task)->member->next;
                break;
            }
            ATTACK(task)->member = ATTACK(task)->member->next;
        }
    }
    if (!ATTACK(task)->member) {
        ATTACK(task)->enemy->flags |= ENEMY_ATTACK_DISPATCHED;
        ATTACK(task)->state = ATTACK_WAIT_FOR_MEMBERS;
        ATTACK(task)->enemy->speed = 0.0F;
        ATTACK(task)->ticks = 0;
        if (ATTACK(task)->enemy->follower) {
            EnemyTask *follower = ATTACK(task)->enemy->follower;
            follower->leader = 0;
            follower->target = &PLAYER_POSITION(ATTACK(task));
            ATTACK(task)->enemy->follower = 0;
        }
    }
}

void squad_attack_wait_for_members(Task *task)
{
    EnemyAttack *a = (EnemyAttack *)task;
    ChainPoint *member = a->enemy->chain;

    if (a->enemy->flags & ENEMY_STOP_REQUEST) {
        for (; member; member = member->next) {
            if (member->flags & ENEMY_ATTACK_REQUEST) {
                member->flags |= ENEMY_ATTACK_PENDING;
                member->flags &= ~ENEMY_ATTACK_REQUEST;
            }
        }
        a->state = ATTACK_WAIT_FOR_CLEAR;
        return;
    }
    if (a->ticks == 0.0F) {
        while (member) {
            if (member->flags & ENEMY_ATTACK_REQUEST) {
                break;
            }
            member = member->next;
            if (!member) {
                a->state = ATTACK_PREPARE;
                a->enemy->flags &= ~ENEMY_ATTACK_REQUEST;
                a->enemy->flags &= ~ENEMY_ATTACK_DISPATCHED;
            }
        }
    }
    if ((unsigned)++a->ticks > a->timing->wait_ticks) {
        for (member = a->enemy->chain; member; member = member->next) {
            if (member->flags & ENEMY_ATTACK_REQUEST) {
                member->flags |= ENEMY_ATTACK_PENDING;
                member->flags &= ~ENEMY_ATTACK_REQUEST;
            }
            member->flags &= ~ENEMY_PLAYER_CONTACT;
        }
        a->state = ATTACK_WAIT_FOR_CLEAR;
        a->ticks = 0;
    }
}

void squad_attack_wait_for_clear(Task *task)
{
    EnemyAttack *a = (EnemyAttack *)task;
    ChainPoint *member;
    int done = 1;

    if (a->ticks++ < 10 * GAME_TICKS_PER_SECOND) {
        for (member = a->enemy->chain; member; member = member->next) {
            if (member->flags & ENEMY_ATTACK_PENDING) {
                done = 0;
                break;
            }
        }
    }
    if (done) {
        a->state = ATTACK_PREPARE;
        a->enemy->flags &= ~ENEMY_ATTACK_REQUEST;
        a->enemy->flags &= ~ENEMY_ATTACK_DISPATCHED;
        a->enemy->flags &= ~ENEMY_PLAYER_CONTACT;
    }
}

Vec3 predict_squad_target(Task *task)
{
    EnemyAttack *a = (EnemyAttack *)task;
    Vec3 result, velocity;
    unsigned ticks = *a->timing->movement_interval;

    /* the skater's last move gives its velocity. the change from the move
     * before gives its acceleration. the result projects both over the ticks
     * a jump takes */
    velocity.x = PLAYER_POSITION(a).x - a->previous.x;
    velocity.y = PLAYER_POSITION(a).y - a->previous.y;
    velocity.z = PLAYER_POSITION(a).z - a->previous.z;
    result.x =
        PLAYER_POSITION(a).x + velocity.x * ticks +
        (velocity.x - (a->previous.x - a->older.x)) * 0.5F * ticks * ticks;
    result.y =
        PLAYER_POSITION(a).y + velocity.y * ticks +
        (velocity.y - (a->previous.y - a->older.y)) * 0.5F * ticks * ticks;
    result.z =
        PLAYER_POSITION(a).z + velocity.z * ticks +
        (velocity.z - (a->previous.z - a->older.z)) * 0.5F * ticks * ticks;
    return result;
}
