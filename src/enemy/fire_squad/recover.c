#include "timing.h"
#include "enemy/enemy_groups.h"
#include "enemy/fire_squad/trail.h"

#pragma opt_common_subs off
void fire_squad_member_end_turn(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    if (MEMBER(task)->animation == FIRE_ANIM_FINISH_TRAIL) {
        MEMBER(task)->state = FIRE_RECOVER;
        MEMBER(task)->action_timer = 0;
        fire->target_yaw = 0;
    } else if (MEMBER(task)->point.flags &
               (ENEMY_TARGET_COMPLETE | ENEMY_STOP_REQUEST)) {
        if (fire->trail) {
            fire->trail->flags |= TRAIL_RETRACTING;
        }
        MEMBER(task)->state = FIRE_RECOVER;
        MEMBER(task)->action_timer = 0;
        fire->target_yaw = 0;
    }
}

void fire_squad_member_recover(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    if (MEMBER(task)->animation != FIRE_ANIM_FINISH_TRAIL) {
        unsigned flags = MEMBER(task)->point.flags;
        if (flags & (ENEMY_TARGET_COMPLETE | ENEMY_STOP_REQUEST)) {
            MEMBER(task)->state = FIRE_APPROACH;
            MEMBER(task)->animation = MEMBER_ANIM_IDLE;
            fire->sequence = 0;
        } else if (MEMBER(task)->group->enemy->speed == 0 &&
                   fire->sequence < FIRE_SQUAD_TARGETS) {
            if (++MEMBER(task)->action_timer >= 5 * GAME_TICKS_PER_SECOND) {
                MEMBER(task)->state = FIRE_CHOOSE_TARGET;
            }
        } else if (flags & ENEMY_WAIT_PATH) {
            MEMBER(task)->state = FIRE_WAIT;
            fire->sequence = 0;
        } else {
            MEMBER(task)->state = FIRE_APPROACH;
            MEMBER(task)->animation = MEMBER_ANIM_IDLE;
            fire->sequence = 0;
        }
        MEMBER(task)->point.flags &= ~ENEMY_ATTACK_REQUEST;
    }
}

void fire_squad_member_stand(Task *task)
{
    handle_member_player_hits(task);
    if (!(MEMBER(task)->point.flags & ENEMY_TARGET_COMPLETE)) {
        MEMBER(task)->state = FIRE_APPROACH;
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
    }
}
