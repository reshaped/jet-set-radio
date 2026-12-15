#include "collision/body_model.h"
#include "enemy/enemy_tracking.h"
#include "runtime.h"
#include "motion/enemy_view.h"
#include "ninja_memory.h"
#include "enemy/onishima/onishima.h"
#include "player/player.h"

#pragma opt_common_subs off

void onishima_start(Task *task)
{
    ONISHIMA(task)->owner->position = ONISHIMA(task)->next_position =
        ONISHIMA(task)->owner->start;
    njMemCopy(&ONISHIMA(task)->owner->rotation,
              &ONISHIMA(task)->owner->initial_rotation, sizeof(Angles));
    ONISHIMA(task)->owner->target = &ONISHIMA(task)->points[1].position;
    ONISHIMA(task)->waypoint_index = 1;
    ONISHIMA(task)->owner->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    ONISHIMA(task)->owner->timer = 0;
    ONISHIMA(task)->route_ticks = 0;
    ONISHIMA(task)->state = ONISHIMA_WAIT_FOR_ACTIVATION;
    ONISHIMA(task)->previous_animation = ONISHIMA_ANIM_REST;
    ONISHIMA(task)->animation = ONISHIMA_ANIM_REST;
    ONISHIMA(task)->target = 0;
}

void onishima_wait_for_activation(Task *task)
{
    if (ONISHIMA(task)->owner->flags & ENEMY_HIDDEN) {
        if (enemy_view_distance(&ONISHIMA(task)->owner->position,
                                ONISHIMA(task)->movement->far_range) < 0) {
            ONISHIMA(task)->owner->flags &= ~ENEMY_HIDDEN;
        } else {
            return;
        }
    }
    ONISHIMA(task)->owner->flags &= ~ENEMY_WAIT_PATH;
    ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
    ONISHIMA(task)->animation = ONISHIMA_ANIM_IDLE;
}

static inline void slow_enemy(Onishima *e)
{
    if (e->owner->speed > 0) {
        e->owner->speed -= e->movement->deceleration;
        if (e->owner->speed < 0) {
            e->owner->speed = 0;
        }
    }
}

void onishima_plan_route(Task *task)
{
    int region;

    ONISHIMA(task)->route_ticks = 0;
    if (player_region < 0 &&
        (ONISHIMA(task)->owner->flags & ONISHIMA_CHASING)) {
        slow_enemy(ONISHIMA(task));
        if (ONISHIMA(task)->owner->flags & ENEMY_AIRBORNE) {
            ONISHIMA(task)->next_position.y +=
                ONISHIMA(task)->owner->vertical_speed;
        }
        return;
    }
    ONISHIMA(task)->owner->region =
        find_enemy_region(enemy_regions, &ONISHIMA(task)->owner->position);
    if (ONISHIMA(task)->owner->region < 0) {
        region = find_enemy_region(enemy_regions,
                                   &ONISHIMA(task)->last_valid_position);
        if (region < 0) {
            slow_enemy(ONISHIMA(task));
        } else {
            ONISHIMA(task)->owner->target =
                &enemy_regions->regions[region].center;
            ONISHIMA(task)->state = ONISHIMA_RETURN_TO_REGION;
        }
        return;
    }
    if (update_enemy_route(ONISHIMA(task)->owner) == ENEMY_OTHER_REGION) {
        ONISHIMA(task)->state = ONISHIMA_FOLLOW_ROUTE;
    } else if (ONISHIMA(task)->owner->flags & ONISHIMA_CHASING) {
        ONISHIMA(task)->state = ONISHIMA_PURSUE_PLAYER;
    } else {
        ONISHIMA(task)->state = ONISHIMA_APPROACH_TARGET;
    }
    check_onishima_hits(task);
}

static inline void chase_player(Onishima *e)
{
    e->state = ONISHIMA_PURSUE_PLAYER;
    e->owner->target = &e->owner->player->position;
    e->owner->flags |= ONISHIMA_CHASING;
    if (e->sounds[ONISHIMA_SOUND_ACTION]) {
        delete_task(&e->sounds[ONISHIMA_SOUND_ACTION]->task);
    }
    if (rand() / RAND_RANGE < 0.5F) {
        e->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
            &e->task, &e->owner->position, ONISHIMA_SFX_CHASE_A);
    } else {
        e->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
            &e->task, &e->owner->position, ONISHIMA_SFX_CHASE_B);
    }
}

void onishima_follow_route(Task *task)
{
    ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
    accelerate_onishima(task, ONISHIMA(task)->movement->speed);
    if ((unsigned)ONISHIMA(task)->route_ticks++ >
        ONISHIMA(task)->movement->move_ticks) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
    }
    if (!follow_onishima_path(task)) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
    }
    if (!(ONISHIMA(task)->owner->flags & ONISHIMA_CHASING) &&
        poll_enemy_trigger(ONISHIMA(task)->owner)) {
        chase_player(ONISHIMA(task));
    }
    check_onishima_hits(task);
}

void onishima_approach_target(Task *task)
{
    float distance;

    ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
    accelerate_onishima(task, ONISHIMA(task)->movement->speed);
    distance = move_onishima_to_target(task);
    if (distance < 0) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->owner->flags &= ~ENEMY_MATCH_LEADER;
    } else if (distance <= ONISHIMA(task)->movement->margin) {
        ONISHIMA(task)->state = ONISHIMA_SELECT_WAYPOINT;
        query_target(&ONISHIMA(task)->owner->position, &ONISHIMA(task)->target);
    }
    if (poll_enemy_trigger(ONISHIMA(task)->owner)) {
        chase_player(ONISHIMA(task));
    }
    check_onishima_hits(task);
}

void onishima_pursue_player(Task *task)
{
    float distance;

    ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
    accelerate_onishima(task, ONISHIMA(task)->movement->speed);
    distance = move_onishima_to_target(task);
    if (distance < 0 || ONISHIMA(task)->owner->region != player_region) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->owner->flags &= ~ENEMY_MATCH_LEADER;
        check_onishima_hits(task);
        return;
    }
    if (distance <= ONISHIMA(task)->movement->distance) {
        ONISHIMA(task)->state = ONISHIMA_TIMED_APPROACH;
        ONISHIMA(task)->owner->flags |= ENEMY_ATTACK_REQUEST;
        ONISHIMA(task)->owner->timer = 0;
        refresh_body_position(ONISHIMA(task)->sphere);
        return;
    }
    rest_onishima_if_due(task);
    check_onishima_hits(task);
}

void onishima_return_to_region(Task *task)
{
    ONISHIMA(task)->animation = ONISHIMA_ANIM_RUN;
    accelerate_onishima(task, ONISHIMA(task)->movement->speed);
    move_onishima_to_target(task);
    ONISHIMA(task)->owner->region =
        find_enemy_region(enemy_regions, &ONISHIMA(task)->owner->position);
    if (ONISHIMA(task)->owner->region >= 0) {
        ONISHIMA(task)->state = ONISHIMA_PLAN_ROUTE;
        ONISHIMA(task)->owner->target =
            &ONISHIMA(task)->owner->player->position;
    }
    check_onishima_hits(task);
}

void onishima_timed_approach(Task *task)
{
    enemy_marker_requested = 1;
    if (!ONISHIMA(task)->owner->timer) {
        if (!ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION]) {
            ONISHIMA(task)->sounds[ONISHIMA_SOUND_ACTION] = play_enemy_sound(
                task, &ONISHIMA(task)->owner->position, ONISHIMA_SFX_AIM);
        }
        ONISHIMA(task)->owner->timer = 1;
        ONISHIMA(task)->repeats = onishima_timing.repeat_count;
        ONISHIMA(task)->animation = ONISHIMA_ANIM_AIM;
        ONISHIMA(task)->overlay_variant = rand() / RAND_RANGE + 0.5F;
    }
    if (ONISHIMA(task)->owner->timer++ >= onishima_timing.interval) {
        ONISHIMA(task)->state = ONISHIMA_FIRE;
        ONISHIMA(task)->owner->timer = onishima_timing.initial_ticks;
    }
    accelerate_onishima(task, ONISHIMA(task)->movement->max_speed);
    move_onishima_to_target(task);
}
