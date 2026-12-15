#include "timing.h"
#include "object/route_guide.h"
#include "motion/angles.h"
#include "enemy/squad/enemy_squads.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_squad.h"
#include "enemy/enemy_tracking.h"
#include "sound/effect_ids.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"
#include "task/draw.h"
#include "stages/stage_targets.h"

void init_enemy_squad(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->state = SQUAD_START;
    s->sound = 0;
    s->segment = create_segment(s->task.id);
}

void destroy_enemy_squad(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    free_segment(s->segment);
    free_effect_id(task->id);
}

#pragma opt_propagation off
void update_enemy_squad(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *member = s->enemy->chain;
    int ready, i, offset;

    if (s->enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    if (s->enemy->flags & ENEMY_STOP_REQUEST) {
        for (; member; member = member->next) {
            member->flags |= ENEMY_STOP_REQUEST;
        }
        s->enemy->leader = 0;
        s->enemy->follower = 0;
        s->state = SQUAD_STOP;
    }
    if (s->enemy->group_target && (s->enemy->group_target)->completed &&
        !(s->enemy->flags & ENEMY_TARGET_COMPLETE)) {
        s->enemy->flags |= (ENEMY_TARGET_COMPLETE | ENEMY_TARGET_SIGNAL);
    }
    if ((s->enemy->flags & ENEMY_TARGET_SIGNAL) &&
        !(s->enemy->flags & SQUAD_ATTACK_ACTIVE)) {
        s->state = SQUAD_SIGNAL;
        s->enemy->flags &= ~ENEMY_TARGET_SIGNAL;
#ifdef NONMATCHING
        if (s->enemy->chain) {
            s->enemy->chain->flags |= ENEMY_TARGET_COMPLETE;
        }
#else
        s->enemy->chain->flags |= ENEMY_TARGET_COMPLETE;
#endif
        s->ticks = 0;
    }
    if (s->sound) {
        if (s->sound->finished) {
            delete_task(&s->sound->task);
            s->sound = 0;
        } else {
            position_effect(s->sound, &s->enemy->position);
        }
    }
    resolve_squad_ground(task);
    enemy_squad_states[s->state](task);
    if (s->enemy->flags & ENEMY_DEPARTED) {
        for (member = s->enemy->chain; member; member = member->next) {
            member->flags |= ENEMY_DEPARTED;
        }
    }
    njPushMatrixEx();
    ready = 0;
    i = 0;
    njUnitMatrix(0);
    njTranslateEx(&s->enemy->position);
    rotate_y(s->enemy->rotation.y + ANGLE_HALF_TURN);
    member = s->enemy->chain;
    if (member) {
        /* offset is member i's byte offset into enemy->formation */
        offset = ((i << 1) + (unsigned)i) * sizeof(float);
        do {
            transform_point((Vec3 *)((char *)s->enemy->formation + offset),
                            &member->goal);
            if (member->flags & MEMBER_CAN_ATTACK) {
                ++ready;
            }
            member = member->next;
            offset += sizeof(Vec3);
            ++i;
        } while (member);
    }
    transform_point(vec_at(s->enemy->formation, s->enemy->count),
                    &s->enemy->goal);
    register_squad_ground_segment(task);
    if (s->enemy->type != ENEMY_DOG && ready > 0 && s->enemy->speed != 0.0F) {
        offer_enemy_group_sound(&s->enemy->position, ready);
    }
    njPopMatrixEx();
    s->enemy->target_position = PLAYER_POSITION(s);
}
#pragma opt_propagation on

void squad_state_start(Task *task)
{
    SQUAD(task)->enemy->position = SQUAD(task)->next_position =
        SQUAD(task)->enemy->start;
    njMemCopy(&SQUAD(task)->enemy->rotation,
              &SQUAD(task)->enemy->initial_rotation, sizeof(Angles));
    SQUAD(task)->enemy->leader = 0;
    SQUAD(task)->enemy->follower = 0;
    SQUAD(task)->enemy->target = &PLAYER_POSITION(SQUAD(task));
    SQUAD(task)->enemy->target_position = PLAYER_POSITION(SQUAD(task));
    SQUAD(task)->step = SQUAD(task)->movement->min_step;
    SQUAD(task)->enemy->timer = 0;
    SQUAD(task)->ticks = 0;
    SQUAD(task)->state = SQUAD_WAIT;
    SQUAD(task)->enemy->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    SQUAD(task)->step = SQUAD(task)->movement->min_step;
}

void squad_state_wait(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *current;
    int clear;
    ChainPoint *member;

    if (s->enemy->flags & ENEMY_HIDDEN) {
        clear = 1;
        for (member = s->enemy->chain; member; member = member->next) {
            if (enemy_view_distance(&member->position,
                                    s->movement->far_range) >= 0.0F) {
                clear = 0;
                break;
            }
        }
        if (clear) {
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
        if (s->enemy->type == ENEMY_PARACHUTIST) {
            s->state = SQUAD_DELAY;
            s->ticks = 0;
        } else {
            s->state = SQUAD_PLAN;
            if (!s->sound) {
                s->sound = play_enemy_cue_sound(task, &s->enemy->position,
                                                s->enemy->type, ENEMY_CUE_WAKE,
                                                s->enemy->count);
            }
        }
    }
}

void squad_state_delay(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    ChainPoint *member = s->enemy->chain;

    if (s->ticks++ < 10 * GAME_TICKS_PER_SECOND) {
        for (; member; member = member->next) {
            if (member->flags & MEMBER_PART_ACTIVE) {
                return;
            }
        }
    }
    s->state = SQUAD_PLAN;
}

static inline void slow_squad(SquadTask *s)
{
    if (s->enemy->speed > 0.0F) {
        s->enemy->speed -= s->movement->deceleration;
        if (s->enemy->speed < 0.0F) {
            s->enemy->speed = 0.0F;
        }
    }
}

void squad_state_plan(Task *task)
{
    int region;

    SQUAD(task)->ticks = 0;
    if (player_region < 0) {
        slow_squad(SQUAD(task));
        return;
    }
    region = find_enemy_region(enemy_regions, &SQUAD(task)->enemy->position);
    SQUAD(task)->enemy->region = region;
    if (region < 0) {
        region = find_enemy_region(enemy_regions, &SQUAD(task)->last);
        if (region < 0) {
            slow_squad(SQUAD(task));
        } else {
            SQUAD(task)->enemy->target = &enemy_regions->regions[region].center;
            SQUAD(task)->state = SQUAD_RETURN;
        }
        return;
    }
    if (update_enemy_route(SQUAD(task)->enemy) == ENEMY_SAME_REGION) {
        SQUAD(task)->state = SQUAD_APPROACH;
    } else {
        SQUAD(task)->state = SQUAD_FOLLOW;
    }
}

static inline void start_attack(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->state = SQUAD_ATTACK;
    s->enemy->flags |= ENEMY_ATTACK_REQUEST;
    mark_squad_head_on(task);
}

void squad_state_follow(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if (player_region >= 0 && enemy_can_target_player() &&
        njDistanceP2P(&PLAYER_POSITION(s), &s->enemy->position) <
            s->movement->distance) {
        start_attack(task);
        if (s->enemy->leader) {
            s->enemy->leader->follower = 0;
            s->enemy->leader = 0;
            s->enemy->target = &PLAYER_POSITION(s);
        }
        return;
    }
    if ((unsigned)s->ticks++ > s->movement->move_ticks) {
        s->state = SQUAD_PLAN;
    }
    if (follow_squad_path(task)) {
        adjust_squad_speed(task, s->movement->speed);
    } else {
        slow_squad(s);
        s->state = SQUAD_PLAN;
        return;
    }
    if (!s->enemy->leader) {
        ++s->enemy->timer;
        choose_squad_target(task);
        pause_squad(task);
    }
}

void squad_state_approach(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if (!s->enemy->leader) {
        choose_squad_target(task);
        ++s->enemy->timer;
    }
    s->enemy->distance = move_squad_to_target(task);
    if (s->enemy->distance < 0.0F ||
        find_enemy_region(enemy_regions, s->enemy->target) !=
            s->enemy->region) {
        s->state = SQUAD_PLAN;
        s->enemy->flags &= ~ENEMY_MATCH_LEADER;
    } else if (s->enemy->leader && s->enemy->distance <= s->movement->margin) {
        s->enemy->flags |= ENEMY_MATCH_LEADER;
        pause_squad(task);
    } else if (s->enemy->leader && s->enemy->distance > s->movement->margin) {
        s->enemy->flags &= ~ENEMY_MATCH_LEADER;
    } else if (s->enemy->distance <= s->movement->distance) {
        if (enemy_can_target_player()) {
            start_attack(task);
        }
    } else {
        pause_squad(task);
    }
}

void squad_state_return(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    adjust_squad_speed(task, s->movement->speed);
    return_squad_to_region(task);
    s->enemy->region = find_enemy_region(enemy_regions, &s->enemy->position);
    if (s->enemy->region >= 0) {
        s->state = SQUAD_PLAN;
        s->enemy->target = &PLAYER_POSITION(s);
    }
}

void squad_state_attack(Task *task)
{
    SquadTask *s = (SquadTask *)task;
    int count;
    ChainPoint *member;

    if (!(s->enemy->flags & ENEMY_ATTACK_REQUEST)) {
        s->state = SQUAD_RECOVER;
        if (s->attack) {
            delete_task(&s->attack->task);
            s->attack = 0;
        }
        return;
    }
    s->enemy->flags |= SQUAD_ATTACK_ACTIVE;
    if (s->enemy->flags & ENEMY_ATTACK_DISPATCHED) {
        if (s->attack) {
            delete_task(&s->attack->task);
            s->attack = 0;
        }
    } else {
        s->enemy->distance = move_squad_to_target(task);
        if (s->attack) {
            if (s->attack->finished) {
                delete_task(&s->attack->task);
                s->attack = 0;
            } else {
                position_effect(s->attack, &s->enemy->position);
            }
        } else {
            count = 0;
            for (member = s->enemy->chain; member; member = member->next) {
                if (member->flags & MEMBER_CAN_ATTACK) {
                    ++count;
                }
            }
            if (count && !s->attack) {
                s->attack = play_enemy_cue_sound(task, &s->enemy->position,
                                                 s->enemy->type,
                                                 ENEMY_CUE_GROUP_ATTACK, count);
            }
        }
        if (!s->enemy->leader) {
            report_enemy_distance(s->enemy->type, s->enemy->count,
                                  s->enemy->distance);
        }
    }
}

void squad_state_recover(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    s->enemy->timer = 0;
    s->enemy->flags &= ~SQUAD_ATTACK_ACTIVE;
    s->enemy->flags &= ~SQUAD_HEAD_ON;
    s->state = SQUAD_PLAN;
}

void squad_state_pause(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    move_squad_to_target(task);
    if (s->enemy->leader) {
        if (s->enemy->leader->flags & SQUAD_TIMED_BRAKE) {
            return;
        }
    } else if (s->enemy->timer++ < s->movement->wait_ticks) {
        return;
    }
    s->enemy->flags &= ~SQUAD_TIMED_BRAKE;
    s->enemy->timer = 0;
    s->state = s->previous;
}

void squad_state_stop(Task *task)
{
    if (SQUAD(task)->enemy->flags & ENEMY_HIDDEN) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    } else if (!build_enemy_patrol_in_range(SQUAD(task)->enemy,
                                            SQUAD(task)->movement->far_range)) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    } else {
        SQUAD(task)->enemy->flags &= ~ENEMY_STOP_REQUEST;
    }
    SQUAD(task)->state = SQUAD_LEAVE;
}

void squad_state_leave(Task *task)
{
    int done = 1;
    ChainPoint *member = SQUAD(task)->enemy->chain;

    if (SQUAD(task)->enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    for (; member; member = member->next) {
        if (!(member->flags & SQUAD_MEMBER_CULLED)) {
            done = 0;
            break;
        }
    }
    if (done) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
    }
    if (SQUAD(task)->enemy->speed < SQUAD(task)->movement->speed * 2.0F) {
        SQUAD(task)->enemy->speed += SQUAD(task)->movement->acceleration * 2.0F;
        if (SQUAD(task)->enemy->speed > SQUAD(task)->movement->speed * 2.0F) {
            SQUAD(task)->enemy->speed = SQUAD(task)->movement->speed * 2.0F;
        }
    }
    if (!follow_squad_path(task)) {
        SQUAD(task)->enemy->flags |= ENEMY_DEPARTED;
        SQUAD(task)->enemy->speed = 0.0F;
    }
}

void squad_state_signal(Task *task)
{
    SquadTask *s = (SquadTask *)task;

    if ((unsigned)++s->ticks > s->movement->delay) {
        s->state = SQUAD_PLAN;
#ifdef NONMATCHING
        if (s->enemy->chain) {
            s->enemy->chain->flags &= ~ENEMY_TARGET_COMPLETE;
        }
#else
        s->enemy->chain->flags &= ~ENEMY_TARGET_COMPLETE;
#endif
    }
}
