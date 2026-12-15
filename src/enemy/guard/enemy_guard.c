#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/guard/enemy_guard.h"
#include "enemy/enemy_tracking.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "task/draw.h"
#include "enemy/squad/enemy_member.h"

#define GUARD_DEPARTURE_SPEED_SCALE 2.0F

void init_enemy_guard(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->state = GUARD_START;
    s->sound = 0;
    s->segment = create_segment(s->task.id);
}

void destroy_enemy_guard(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    free_segment(s->segment);
    free_effect_id(task->id);
}

#pragma opt_propagation off
void update_enemy_guard(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *member = s->enemy->chain;
    int i, offset;

    if (s->enemy->flags & ENEMY_STOP_REQUEST) {
        for (; member; member = member->next) {
            member->flags |= ENEMY_STOP_REQUEST;
        }
        s->enemy->leader = 0;
        s->enemy->follower = 0;
        s->state = GUARD_STOP;
    }
    if (s->enemy->flags & ENEMY_ATTACK_REQUEST) {
        s->state = GUARD_ATTACK;
    }
    if (s->sound) {
        if (s->sound->finished) {
            delete_task(&s->sound->task);
            s->sound = 0;
        } else {
            position_effect(s->sound, &s->enemy->position);
        }
    }
    resolve_guard_ground(task);
    enemy_guard_states[s->state](task);
    if (s->enemy->flags & ENEMY_DEPARTED) {
        for (member = s->enemy->chain; member; member = member->next) {
            member->flags |= ENEMY_DEPARTED;
        }
    }
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&s->enemy->position);
    rotate_y(s->enemy->rotation.y + ANGLE_HALF_TURN);
    i = 0;
    member = s->enemy->chain;
    /* the chain's members take formation[0] onward as their goals. the
     * group takes the vector after the last member's. (char *)formation +
     * offset is &formation[i] */
    if (member) {
        offset = ((i << 1) + (unsigned)i) * sizeof(float);
        do {
            transform_point((Vec3 *)((char *)s->enemy->formation + offset),
                            &member->goal);
            member = member->next;
            offset += sizeof(Vec3);
            ++i;
        } while (member);
    }
    transform_point(vec_at(s->enemy->formation, i), &s->enemy->goal);
    register_guard_ground_segment(task);
    njPopMatrixEx();
    s->enemy->target_position = PLAYER_POSITION(s);
}
#pragma opt_propagation on

void enemy_guard_start(Task *task)
{
    SQUAD(task)->enemy->position = SQUAD(task)->next_position =
        SQUAD(task)->enemy->start;
    njMemCopy(&SQUAD(task)->enemy->rotation,
              &SQUAD(task)->enemy->initial_rotation, sizeof(Angles));
    SQUAD(task)->enemy->leader = 0;
    SQUAD(task)->enemy->follower = 0;
    SQUAD(task)->enemy->target = &PLAYER_POSITION(SQUAD(task));
    SQUAD(task)->enemy->target_position = PLAYER_POSITION(SQUAD(task));
    SQUAD(task)->enemy->timer = 0;
    SQUAD(task)->ticks = 0;
    SQUAD(task)->state = GUARD_WAIT;
    SQUAD(task)->enemy->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    SQUAD(task)->step = SQUAD(task)->movement->min_step;
}

void enemy_guard_wait(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *current;
    int unseen;
    ChainPoint *member;

    if (s->enemy->flags & ENEMY_HIDDEN) {
        unseen = 1;
        for (member = s->enemy->chain; member; member = member->next) {
            if (enemy_view_distance(&member->position,
                                    s->movement->far_range) >= 0.0F) {
                unseen = 0;
                break;
            }
        }
        if (unseen) {
            s->enemy->flags &= ~ENEMY_HIDDEN;
            for (member = s->enemy->chain; member; member = member->next) {
                member->flags &= ~ENEMY_HIDDEN;
            }
        } else {
            return;
        }
    }
    if (poll_enemy_trigger(s->enemy)) {
        current = s->enemy->chain;
        s->enemy->flags &= ~ENEMY_WAIT_PATH;
        for (; current; current = current->next) {
            current->flags &= ~ENEMY_WAIT_PATH;
        }
        s->state = GUARD_PLAN;
        if (!s->sound) {
            s->sound = play_enemy_cue_sound(task, &s->enemy->position,
                                            s->enemy->type, ENEMY_CUE_WAKE, 1);
        }
    }
}

static inline void slow_guard(SquadTask *s)
{
    if (s->enemy->speed > 0.0F) {
        s->enemy->speed -= s->movement->deceleration;
        if (s->enemy->speed < 0.0F) {
            s->enemy->speed = 0.0F;
        }
    }
}

void enemy_guard_plan(Task *task)
{
    SQUAD(task)->ticks = 0;
    if (player_region < 0) {
        slow_guard(SQUAD(task));
        return;
    }
    SQUAD(task)->enemy->region =
        find_enemy_region(enemy_regions, &SQUAD(task)->enemy->position);
    if (SQUAD(task)->enemy->region < 0) {
        slow_guard(SQUAD(task));
        return;
    }
    if (update_enemy_route(SQUAD(task)->enemy) == ENEMY_SAME_REGION) {
        SQUAD(task)->state = GUARD_APPROACH;
    } else {
        SQUAD(task)->state = GUARD_FOLLOW;
    }
}

static inline void start_attack(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->state = GUARD_ATTACK;
    s->enemy->flags |= ENEMY_ATTACK_REQUEST;
}

void enemy_guard_follow(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if (player_region >= 0 && enemy_can_target_player() &&
        poll_enemy_trigger(s->enemy)) {
        start_attack(task);
        return;
    }
    if ((unsigned)s->ticks++ > s->movement->move_ticks) {
        s->state = GUARD_PLAN;
    }
    if (follow_guard_path(task)) {
        adjust_guard_speed(task, s->movement->speed);
    } else {
        slow_guard(s);
        s->state = GUARD_PLAN;
        return;
    }
    ++s->enemy->timer;
    pause_guard_on_timeout(task);
}

void enemy_guard_approach(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if (enemy_can_target_player() && poll_enemy_trigger(s->enemy)) {
        start_attack(task);
        return;
    }
    ++s->enemy->timer;
    if (move_guard_to_target(task) < 0.0F) {
        s->state = GUARD_PLAN;
        s->enemy->flags &= ~ENEMY_MATCH_LEADER;
    } else {
        pause_guard_on_timeout(task);
    }
}

void enemy_guard_attack(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if (!(s->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        s->state = GUARD_RECOVER;
    } else {
        s->enemy->flags |= SQUAD_ATTACK_ACTIVE;
    }
}

void enemy_guard_recover(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->enemy->timer = 0;
    s->enemy->flags &= ~SQUAD_ATTACK_ACTIVE;
    s->enemy->flags &= ~SQUAD_HEAD_ON;
    s->state = GUARD_PLAN;
}

void enemy_guard_pause(Task *task)
{
    move_guard_to_target(task);
    if (SQUAD(task)->enemy->timer++ < SQUAD(task)->movement->wait_ticks) {
        return;
    }
    SQUAD(task)->enemy->flags &= ~SQUAD_TIMED_BRAKE;
    SQUAD(task)->enemy->timer = 0;
    SQUAD(task)->state = SQUAD(task)->previous;
}

void enemy_guard_stop(Task *task)
{
    if (SQUAD(task)->enemy->flags & ENEMY_HIDDEN) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    } else if (!build_enemy_patrol_in_range(SQUAD(task)->enemy,
                                            SQUAD(task)->movement->far_range)) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    } else {
        SQUAD(task)->enemy->flags &= ~ENEMY_STOP_REQUEST;
    }
    SQUAD(task)->state = GUARD_LEAVE;
}

void enemy_guard_leave(Task *task)
{
    int culled = 1;
    ChainPoint *member = SQUAD(task)->enemy->chain;

    if (SQUAD(task)->enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    for (; member; member = member->next) {
        if (!(member->flags & MEMBER_CULLED)) {
            culled = 0;
            break;
        }
    }
    if (culled) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    }
    if (SQUAD(task)->enemy->speed <
        SQUAD(task)->movement->speed * GUARD_DEPARTURE_SPEED_SCALE) {
        SQUAD(task)->enemy->speed +=
            SQUAD(task)->movement->acceleration * GUARD_DEPARTURE_SPEED_SCALE;
        if (SQUAD(task)->enemy->speed >
            SQUAD(task)->movement->speed * GUARD_DEPARTURE_SPEED_SCALE) {
            SQUAD(task)->enemy->speed =
                SQUAD(task)->movement->speed * GUARD_DEPARTURE_SPEED_SCALE;
        }
    }
    if (!follow_guard_path(task)) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
        SQUAD(task)->enemy->speed = 0.0F;
    }
}
