#pragma opt_common_subs off
#include "timing.h"
#include "object/route_guide.h"
#include "motion/angles.h"
#include "motion/aim.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/turban/turban.h"
#include "enemy/enemy_tracking.h"
#include "player/player.h"

/* turban_start_trail plays TURBAN_SFX_TRAIL_EXTEND when ticks reaches this.
 * the trail grows on each tick that starts with ticks past it */
#define TRAIL_EXTEND_TICK 15.0F

/* the samples the trail gains on each tick past TRAIL_EXTEND_TICK */
#define TRAIL_GROWTH 2

/* turban_patrol runs up to this many times move_speed, and gains this many
 * times acceleration a tick */
#define PATROL_SPEED_SCALE 2.0F

/* turban_prepare_jump plans the top of a jump this far above the higher of
 * its two ends */
#define JUMP_CLEARANCE 20.0F

void turban_start(Task *task)
{
    TURBAN(task)->owner->position = TURBAN(task)->position =
        TURBAN(task)->owner->start;
    njMemCopy(&TURBAN(task)->owner->rotation,
              &TURBAN(task)->owner->initial_rotation, sizeof(Angles));
    TURBAN(task)->owner->target = &TURBAN(task)->owner->player->position;
    TURBAN(task)->owner->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    TURBAN(task)->owner->timer = 0;
    TURBAN(task)->ticks = 0;
    TURBAN(task)->state = TURBAN_WAIT_FOR_PATH;
    TURBAN(task)->previous_animation = TURBAN_ANIM_REST;
    TURBAN(task)->animation = TURBAN_ANIM_REST;
    TURBAN(task)->trail_length = 0;
}

static inline void play_action_sound(Turban *enemy, int code)
{
    if (enemy->sounds[TURBAN_SOUND_ACTION]) {
        delete_task(&enemy->sounds[TURBAN_SOUND_ACTION]->task);
    }
    enemy->sounds[TURBAN_SOUND_ACTION] =
        play_enemy_sound(&enemy->task, &enemy->owner->position, code);
}

void turban_wait_for_path(Task *task)
{
    if (TURBAN(task)->owner->flags & ENEMY_HIDDEN) {
        if (enemy_view_distance(&TURBAN(task)->owner->position,
                                TURBAN(task)->settings->view_range) < 0.0F) {
            TURBAN(task)->owner->flags &= ~ENEMY_HIDDEN;
        } else {
            return;
        }
    }
    if (poll_enemy_trigger(TURBAN(task)->owner)) {
        TURBAN(task)->owner->flags &= ~ENEMY_WAIT_PATH;
        TURBAN(task)->state = TURBAN_WAIT_FOR_WAKE;
        TURBAN(task)->animation = TURBAN_ANIM_WAKE;
        play_action_sound(TURBAN(task), TURBAN_SFX_WAKE);
    }
}

void turban_wait_for_wake(Task *task)
{
    if (TURBAN(task)->animation != TURBAN_ANIM_WAKE) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
    }
}

static inline void slow_enemy(Turban *enemy)
{
    if (enemy->owner->speed > 0.0F) {
        enemy->owner->speed -= enemy->settings->deceleration;
        if (enemy->owner->speed < 0.0F) {
            enemy->owner->speed = 0.0F;
        }
    }
}

void turban_plan_route(Task *task)
{
    int region;
    TURBAN(task)->ticks = 0;
    if (player_region < 0) {
        slow_enemy(TURBAN(task));
        if (TURBAN(task)->owner->flags & ENEMY_AIRBORNE) {
            TURBAN(task)->position.y += TURBAN(task)->owner->vertical_speed;
        }
        return;
    }
    TURBAN(task)->owner->region =
        find_enemy_region(enemy_regions, &TURBAN(task)->owner->position);
    if (TURBAN(task)->owner->region < 0) {
        region = find_enemy_region(enemy_regions,
                                   &TURBAN(task)->last_valid_position);
        if (region < 0) {
            slow_enemy(TURBAN(task));
        } else {
            TURBAN(task)->owner->target =
                &enemy_regions->regions[region].center;
            TURBAN(task)->state = TURBAN_RETURN_TO_REGION;
        }
        return;
    }
    if (update_enemy_route(TURBAN(task)->owner) == ENEMY_OTHER_REGION) {
        TURBAN(task)->state = TURBAN_FOLLOW_PATH;
    } else {
        TURBAN(task)->state = TURBAN_APPROACH_TARGET;
    }
}

void turban_follow_path(Task *task)
{
    TURBAN(task)->animation = TURBAN_ANIM_RUN;
    accelerate_turban(TURBAN(task), TURBAN(task)->settings->move_speed);
    if ((unsigned)TURBAN(task)->ticks++ > TURBAN(task)->settings->route_ticks) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
    }
    if (!follow_turban_path(TURBAN(task))) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
    }
    if (choose_turban_jump(TURBAN(task))) {
        TURBAN(task)->state = TURBAN_PREPARE_JUMP;
    } else {
        rest_turban_if_due(TURBAN(task));
    }
}

void turban_approach_target(Task *task)
{
    float distance;
    TURBAN(task)->animation = TURBAN_ANIM_RUN;
    accelerate_turban(TURBAN(task), TURBAN(task)->settings->move_speed);
    distance = move_turban_to_target(TURBAN(task));
    if (distance < 0.0F || TURBAN(task)->owner->region != player_region) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
        TURBAN(task)->owner->flags &= ~ENEMY_MATCH_LEADER;
    } else if (distance <= TURBAN(task)->settings->attack_distance) {
        TURBAN(task)->state = TURBAN_START_TRAIL;
        TURBAN(task)->animation = TURBAN_ANIM_TRAIL_START;
        TURBAN(task)->owner->flags |= ENEMY_ATTACK_REQUEST;
        TURBAN(task)->owner->timer = 0;
        TURBAN(task)->ticks = 0;
        TURBAN(task)->owner->speed = 0.0F;
    } else {
        rest_turban_if_due(TURBAN(task));
    }
}

void turban_return_to_region(Task *task)
{
    TURBAN(task)->animation = TURBAN_ANIM_RUN;
    accelerate_turban(TURBAN(task), TURBAN(task)->settings->move_speed);
    move_turban_to_target(TURBAN(task));
    TURBAN(task)->owner->region =
        find_enemy_region(enemy_regions, &TURBAN(task)->owner->position);
    if (TURBAN(task)->owner->region >= 0) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
        TURBAN(task)->owner->target = &TURBAN(task)->owner->player->position;
    }
}

void turban_start_trail(Task *task)
{
    enemy_marker_requested = 1;
    aim_turban_at_player(TURBAN(task));
    if (TURBAN(task)->animation != TURBAN_ANIM_TRAIL_START) {
        enemy_marker_requested = 1;
        TURBAN(task)->state = TURBAN_PURSUE_PLAYER;
        TURBAN(task)->ticks = 0;
        play_action_sound(TURBAN(task), TURBAN_SFX_TRAIL_LOOP);
    }
    if (TURBAN(task)->ticks++ > TRAIL_EXTEND_TICK) {
        int *length = &TURBAN(task)->trail_length;
        *length = *length + TRAIL_GROWTH;
        if (TURBAN(task)->trail_length >= TURBAN_TRAIL_POINTS) {
            TURBAN(task)->trail_length = TURBAN_TRAIL_POINTS - 1;
        }
    }
    /* @bug the increment above leaves ticks at 1 or more, so
     * TURBAN_SFX_TRAIL_START never plays */
    if (!TURBAN(task)->ticks) {
        play_action_sound(TURBAN(task), TURBAN_SFX_TRAIL_START);
    } else if (TURBAN(task)->ticks == TRAIL_EXTEND_TICK) {
        play_action_sound(TURBAN(task), TURBAN_SFX_TRAIL_EXTEND);
    }
}

void turban_pursue_player(Task *task)
{
    Vec3 delta = TURBAN(task)->owner->position;
    float distance;
    enemy_marker_requested = 1;
    if (!(TURBAN(task)->owner->flags & ENEMY_ATTACK_REQUEST)) {
        TURBAN(task)->state = TURBAN_END_TRAIL;
        TURBAN(task)->owner->timer = 0;
        return;
    }
    TURBAN(task)->owner->flags |= TURBAN_TRAIL_ACTIVE;
    njSubVector(&delta, &TURBAN(task)->owner->player->position);
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    if (distance > TURBAN(task)->settings->attack_distance ||
        TURBAN(task)->ticks++ > GAME_TICKS_PER_SECOND || player_region < 0) {
        TURBAN(task)->state = TURBAN_END_TRAIL;
        TURBAN(task)->animation = TURBAN_ANIM_TRAIL_END;
        TURBAN(task)->owner->timer = 0;
        TURBAN(task)->ticks = 0;
        return;
    }
    aim_turban_at_player(TURBAN(task));
    report_enemy_distance(TURBAN(task)->owner->type, TURBAN(task)->owner->count,
                          TURBAN(task)->owner->distance);
}

void turban_end_trail(Task *task)
{
    int *length;
    aim_turban_at_player(TURBAN(task));
    if (TURBAN(task)->animation != TURBAN_ANIM_TRAIL_END) {
        TURBAN(task)->owner->flags &= ~TURBAN_TRAIL_ACTIVE;
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
        TURBAN(task)->owner->flags &= ~ENEMY_ATTACK_REQUEST;
        TURBAN(task)->owner->timer = 0;
    }
    length = &TURBAN(task)->trail_length;
    *length = *length - 1;
    if (TURBAN(task)->trail_length < 0) {
        TURBAN(task)->trail_length = 0;
    }
}

void turban_rest(Task *task)
{
    TURBAN(task)->animation = TURBAN_ANIM_SLOW;
    if (TURBAN(task)->owner->speed > 0.0F) {
        TURBAN(task)->owner->speed -= TURBAN(task)->settings->deceleration;
        if (TURBAN(task)->owner->speed < 0.0F) {
            TURBAN(task)->owner->speed = 0.0F;
        } else {
            move_turban_to_target(TURBAN(task));
            TURBAN(task)->owner->speed -= TURBAN(task)->settings->acceleration;
        }
    }
    if (TURBAN(task)->owner->timer++ < TURBAN(task)->settings->rest_ticks) {
        return;
    }
    TURBAN(task)->owner->flags &= ~TURBAN_RESTING;
    TURBAN(task)->owner->timer = 0;
    TURBAN(task)->state = TURBAN(task)->previous_state;
}

void turban_wait_for_patrol(Task *task)
{
    if (TURBAN(task)->owner->flags & ENEMY_HIDDEN) {
        TURBAN(task)->owner->flags |= ENEMY_DEPARTED;
    } else if (!build_enemy_patrol_in_range(
                   TURBAN(task)->owner, TURBAN(task)->settings->view_range)) {
        TURBAN(task)->owner->flags |= ENEMY_DEPARTED;
    } else {
        TURBAN(task)->owner->flags &= ~ENEMY_STOP_REQUEST;
    }
    TURBAN(task)->state = TURBAN_PATROL;
    TURBAN(task)->animation = TURBAN_ANIM_RUN;
}

#pragma opt_common_subs on
void turban_patrol(Task *task)
{
    if (TURBAN(task)->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    if (TURBAN(task)->owner->speed <
        TURBAN(task)->settings->move_speed * PATROL_SPEED_SCALE) {
        TURBAN(task)->owner->speed +=
            TURBAN(task)->settings->acceleration * PATROL_SPEED_SCALE;
        if (TURBAN(task)->owner->speed >
            TURBAN(task)->settings->move_speed * PATROL_SPEED_SCALE) {
            TURBAN(task)->owner->speed =
                TURBAN(task)->settings->move_speed * PATROL_SPEED_SCALE;
        }
    }
    if (!follow_turban_path(TURBAN(task))) {
        TURBAN(task)->owner->flags |= ENEMY_DEPARTED;
        TURBAN(task)->owner->speed = 0.0F;
    }
}

#pragma opt_common_subs off

void turban_prepare_jump(Task *task)
{
    Vec3 origin, delta;
    float rise, fall, factor, distance;
    unsigned up_ticks, down_ticks;

    TURBAN(task)->animation = TURBAN_ANIM_JUMP;
    if (TURBAN(task)->owner->position.y < TURBAN(task)->destination.y) {
        fall = JUMP_CLEARANCE;
        rise = TURBAN(task)->destination.y + fall -
               TURBAN(task)->owner->position.y;
    } else {
        rise = JUMP_CLEARANCE;
        fall = TURBAN(task)->owner->position.y + rise -
               TURBAN(task)->destination.y;
    }
    factor = 2.0F / TURBAN(task)->settings->gravity;
    up_ticks = (unsigned)ceil(game_sqrt(factor * rise));
    down_ticks = (unsigned)ceil(game_sqrt(factor * fall));
    TURBAN(task)->jump_speed = TURBAN(task)->settings->gravity * up_ticks;
    origin = TURBAN(task)->owner->position;
    delta = TURBAN(task)->destination;
    delta.y = origin.y = 0.0F;
    njSubVector(&delta, &origin);
    distance = game_sqrt(delta.x * delta.x + delta.z * delta.z);
    TURBAN(task)->owner->speed = distance / (up_ticks + down_ticks);
    if (distance != 0.0F) {
        njUnitVector(&delta);
        TURBAN(task)->direction = delta;
    } else {
        TURBAN(task)->direction.z = 0.0F;
        TURBAN(task)->direction.y = 0.0F;
        TURBAN(task)->direction.x = 0.0F;
    }
    aim_toward_vector(&TURBAN(task)->owner->rotation, &delta, ANGLE_HALF_TURN);
    step_turban_jump(TURBAN(task));
    TURBAN(task)->state = TURBAN_JUMP;
    play_action_sound(TURBAN(task), TURBAN_SFX_JUMP);
    TURBAN(task)->fall_sound_played = 0;
}

void turban_jump(Task *task)
{
    step_turban_jump(TURBAN(task));
    if (!TURBAN(task)->fall_sound_played &&
        !TURBAN(task)->sounds[TURBAN_SOUND_ACTION] &&
        TURBAN(task)->jump_speed < 0.0F) {
        TURBAN(task)->sounds[TURBAN_SOUND_ACTION] = play_enemy_sound(
            task, &TURBAN(task)->owner->position, TURBAN_SFX_FALL);
        TURBAN(task)->fall_sound_played = 1;
    }
    if (!(TURBAN(task)->owner->flags & ENEMY_AIRBORNE)) {
        TURBAN(task)->state = TURBAN_LAND;
        TURBAN(task)->animation = TURBAN_ANIM_LAND;
        TURBAN(task)->jump_speed = 0.0F;
        TURBAN(task)->owner->vertical_speed = 0.0F;
    }
}

void turban_land(Task *task)
{
    if (TURBAN(task)->owner->speed > 0.0F) {
        TURBAN(task)->owner->speed -= TURBAN(task)->settings->deceleration;
    }
    if (TURBAN(task)->animation != TURBAN_ANIM_LAND) {
        TURBAN(task)->state = TURBAN_PLAN_ROUTE;
        TURBAN(task)->owner->target_region = -1;
    }
}
