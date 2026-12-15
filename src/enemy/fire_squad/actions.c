#include "timing.h"
#include "enemy/fire_squad/fire_squad.h"
#include "motion/angles.h"
#include "object/route_guide.h"
#include "enemy/enemy_groups.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "motion/aim.h"
#include "enemy/fire_squad/trail.h"

#pragma opt_common_subs off
void fire_squad_member_wait(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    if (MEMBER(task)->point.flags & ENEMY_STOP_REQUEST) {
        MEMBER(task)->state = FIRE_APPROACH;
        MEMBER(task)->animation = MEMBER_ANIM_STRIDE;
    } else if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
        MEMBER(task)->state = FIRE_WAKE;
        MEMBER(task)->animation = MEMBER_ANIM_WAKE;
        if (fire->trail) {
            delete_task(&fire->trail->task);
        }
        fire->trail = 0;
        fire->source.duration = GAME_TICKS_PER_SECOND;
        fire->trail =
            create_fire_squad_member_trail(task, &fire->source, fire->fast);
    } else {
        handle_member_player_hits(task);
        if (rand() / RAND_RANGE < 1.0F / (20 * GAME_TICKS_PER_SECOND)) {
            MEMBER(task)->state = FIRE_CHOOSE_TARGET;
        }
    }
}

void fire_squad_member_wake(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    if (MEMBER(task)->frame >= MEMBER(task)->base->frames - 1 &&
        (fire->trail->flags & TRAIL_FINISHED)) {
        delete_task(&fire->trail->task);
        fire->trail = 0;
        MEMBER(task)->state = FIRE_APPROACH;
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
    }
}

void fire_squad_member_approach(Task *task)
{
    move_member_towards_target(task);
    if (MEMBER(task)->point.flags & ENEMY_ATTACK_REQUEST) {
        MEMBER(task)->state = FIRE_TURN;
    } else if (MEMBER(task)->point.flags & ENEMY_TARGET_COMPLETE) {
        MEMBER(task)->state = FIRE_STAND;
        MEMBER(task)->animation = FIRE_ANIM_LOOP;
        MEMBER(task)->point.flags &= ~MEMBER_CLOSE_TO_PLAYER;
        MEMBER(task)->point.speed = 0;
    } else {
        handle_member_player_hits(task);
        if ((MEMBER(task)->point.flags & MEMBER_CAN_ATTACK) &&
            MEMBER(task)->point.speed == 0 &&
            rand() / RAND_RANGE < 1.0F / (20 * GAME_TICKS_PER_SECOND)) {
            MEMBER(task)->state = FIRE_CHOOSE_TARGET;
        }
    }
}

void fire_squad_member_turn(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    MEMBER(task)->state = FIRE_TRACK_TARGET;
    MEMBER(task)->animation = FIRE_ANIM_WINDUP;
    if (fire->trail) {
        delete_task(&fire->trail->task);
    }
    fire->trail = 0;
    /* the aim starts a fifth of a second behind enemy_player_history's
     * newest sample. the ring holds GAME_TICKS_PER_SECOND samples */
    fire->history = enemy_history_index + (-GAME_TICKS_PER_SECOND / 5.0F);
    if (fire->history < 0) {
        fire->history += GAME_TICKS_PER_SECOND;
    }
    if (fire->fast == 1) {
        fire->source.duration = 5 * GAME_TICKS_PER_SECOND;
    } else {
        fire->source.duration = 3 * GAME_TICKS_PER_SECOND;
    }
    turn_enemy_member(task);
    enemy_marker_requested = 1;
}

void fire_squad_member_track_target(Task *task)
{
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    turn_enemy_member(task);
    enemy_marker_requested = 1;
    {
        Vec3 delta;
        Angles aim = fire_squad_initial_angles;
        Vec3 *target;
        unsigned idx, offset;
        if (fire->history >= GAME_TICKS_PER_SECOND) {
            fire->history = 0;
        }
        idx = fire->history++;
        /* target is &enemy_player_history[idx] */
        offset = idx << 1;
        offset += idx;
        offset <<= 2;
        target = (Vec3 *)((char *)enemy_player_history + offset);
        delta.x = target->x - MEMBER(task)->point.position.x;
        delta.y =
            target->y - (MEMBER(task)->point.position.y + FIRE_AIM_HEIGHT);
        delta.z = target->z - MEMBER(task)->point.position.z;
        aim_toward_vector(&aim, &delta, ANGLE_HALF_TURN);
        fire->pitch = aim.x;
    }
    if (MEMBER(task)->animation == FIRE_ANIM_FINISH_TRAIL) {
        MEMBER(task)->state = FIRE_RESUME;
    } else if (route_guide_active ||
               (MEMBER(task)->point.flags &
                (ENEMY_TARGET_COMPLETE | ENEMY_STOP_REQUEST))) {
        if (fire->trail) {
            fire->trail->flags |= TRAIL_RETRACTING;
        }
        MEMBER(task)->state = FIRE_RESUME;
    }
}

void fire_squad_member_resume(Task *task)
{
    if (MEMBER(task)->animation != FIRE_ANIM_FINISH_TRAIL) {
        MEMBER(task)->state = FIRE_APPROACH;
        MEMBER(task)->animation = MEMBER_ANIM_IDLE;
        MEMBER(task)->point.flags &= ~ENEMY_ATTACK_REQUEST;
    }
}
