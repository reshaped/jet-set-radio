#include "timing.h"
#include "enemy/karate/karate.h"

void guard_member_approach(Task *task)
{
    move_member_towards_target(task);
    if (MEMBER(task)->group->enemy->flags & ENEMY_ATTACK_REQUEST) {
        MEMBER(task)->state = GUARD_MEMBER_TURN;
        MEMBER(task)->action_timer = 0;
    }
}

void guard_member_turn(Task *task)
{
    if (++MEMBER(task)->action_timer > (GAME_TICKS_PER_SECOND * 0.5F)) {
        MEMBER(task)->animation = GUARD_ANIM_CHOOSE_ATTACK;
        MEMBER(task)->state = GUARD_MEMBER_WAIT_FOR_ATTACK;
    }
    turn_enemy_member(task);
}

void guard_member_wait_for_attack(Task *task)
{
    if (!(MEMBER(task)->group->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        MEMBER(task)->state = GUARD_MEMBER_APPROACH;
    }
}
