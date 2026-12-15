#include "timing.h"
#pragma opt_common_subs off
#pragma opt_propagation off
#include "enemy/denki/denki.h"

/* the value update_part_timers restarts a part's timer at. the timer counts
 * down a tick at a time while a charge or a burst runs */
#define PART_SHOW_TICKS 9

void denki_start(Denki *enemy)
{
    enemy->owner->flags |= DENKI_CULLED | ENEMY_HIDDEN;
    enemy->state = DENKI_WAIT_FOR_ACTIVATION;
}

void denki_wait_for_activation(Denki *enemy)
{
    if (enemy->owner->flags & DENKI_CULLED) {
        enemy->owner->flags &= ~ENEMY_HIDDEN;
        enemy->state = DENKI_CHARGE;
        enemy->owner->timer = denki_timing.charge_ticks;
    } else if (enemy->owner->flags & ENEMY_STOP_REQUEST) {
        enemy->owner->flags |= ENEMY_DEPARTED;
        delete_task(&enemy->task);
    }
}

static inline void update_part_timers(Denki *enemy)
{
    /* offset is i's byte offset into part_timers and part_yaws */
    int offset, i = 0;
    if (i < DENKI_PARTS) {
        offset = i;
        do {
            if (--*(int *)((char *)enemy->part_timers + offset) <
                -enemy->part_delay) {
                *(int *)((char *)enemy->part_timers + offset) = PART_SHOW_TICKS;
                *(int *)((char *)enemy->part_yaws + offset) =
                    (int)(rand() / RAND_RANGE * 65536.0F);
            }
            ++i;
            offset += sizeof(int);
        } while (i < DENKI_PARTS);
    }
}

static inline void play_denki_sound(Denki *enemy, int code)
{
    if (enemy->sound) {
        delete_task(&enemy->sound->task);
    }
    enemy->sound =
        play_enemy_sound(&enemy->task, &enemy->owner->position, code);
}

void denki_charge(Denki *enemy)
{
    offer_enemy_sound(&enemy->owner->position, ENEMY_SOUND_36_CHARGE);
    update_part_timers(enemy);
    if (--enemy->part_delay < 0) {
        enemy->part_delay = 0;
    }
    enemy->detail_scale += DENKI_DETAIL_SCALE_MAX / denki_timing.charge_ticks;
    if (enemy->detail_scale > DENKI_DETAIL_SCALE_MAX) {
        enemy->detail_scale = DENKI_DETAIL_SCALE_MAX;
    }
    if ((int)--enemy->owner->timer < 0) {
        enemy->owner->timer = 0;
        if (poll_enemy_trigger(enemy->owner)) {
            enemy->state = DENKI_WAIT_FOR_WINDUP;
            enemy->owner->timer = denki_timing.release_ticks;
            enemy->animation = DENKI_ANIM_WINDUP;
            enemy->released = 0;
            enemy->part_delay = 0;
            enemy->part_timers[0] = 1;
            enemy->part_timers[1] = 1;
            enemy->part_timers[2] = 1;
            enemy->detail_scale = DENKI_DETAIL_SCALE_MAX;
            play_denki_sound(enemy, DENKI_SFX_WINDUP);
        }
    }
}

void denki_wait_for_windup(Denki *enemy)
{
    if (enemy->animation != DENKI_ANIM_WINDUP) {
        enemy->state = DENKI_RELEASE_WAVES;
        enemy->part_timers[0] = 0;
        enemy->part_timers[1] = 15;
        enemy->part_timers[2] = 30;
    }
}

void denki_release_waves(Denki *enemy)
{
    update_part_timers(enemy);
    if (++enemy->part_delay > DENKI_PART_DELAY_MAX_F) {
        enemy->part_delay = DENKI_PART_DELAY_MAX;
    }
    {
        float *scale = &enemy->detail_scale;
        *scale -= DENKI_DETAIL_SCALE_MAX /
                  (denki_timing.release_ticks * denki_timing.waves);
    }
    if (enemy->detail_scale < DENKI_DETAIL_SCALE_MIN) {
        enemy->detail_scale = DENKI_DETAIL_SCALE_MIN;
    }
    if (++enemy->owner->timer > denki_timing.release_ticks) {
        Vec3 midpoint, position;
        midpoint.x =
            (enemy->detail_points[0].x + enemy->detail_points[1].x) * 0.5F;
        midpoint.y =
            (enemy->detail_points[0].y + enemy->detail_points[1].y) * 0.5F;
        midpoint.z =
            (enemy->detail_points[0].z + enemy->detail_points[1].z) * 0.5F;
        njPushMatrixEx();
        njSetMatrix(0, MATRIX_ARG(enemy->task.matrix));
        transform_point(&midpoint, &position);
        njPopMatrixEx();
        spawn_denki_wave(&position, enemy->owner->rotation.y);
        play_denki_sound(enemy, DENKI_SFX_RELEASE);
        enemy->owner->timer = 0;
        if (++enemy->released >= denki_timing.waves) {
            enemy->state = DENKI_COOLDOWN;
            enemy->animation = DENKI_ANIM_RESET;
            enemy->part_delay = DENKI_PART_DELAY_MAX;
            enemy->detail_scale = DENKI_DETAIL_SCALE_MIN;
        }
    }
}

void denki_cooldown(Denki *enemy)
{
    if (enemy->animation != DENKI_ANIM_RESET) {
        enemy->state = DENKI_CHARGE;
        enemy->owner->timer =
            (int)(denki_timing.charge_ticks +
                  rand() / RAND_RANGE * (2.0F * GAME_TICKS_PER_SECOND));
    }
}

void register_denki_collision(Denki *enemy)
{
    if (enemy->owner->flags & (DENKI_CULLED | ENEMY_HIDDEN)) {
        return;
    }
    if (enemy->owner->distance < DENKI_CONTACT_DISTANCE) {
        register_body_motion(enemy->capsule, 0, 0, 0, enemy->task.id, 0);
        if (enemy->state != DENKI_COOLDOWN) {
            register_body_motion(enemy->sphere, 0, 0, 0, enemy->task.id, 0);
        }
    } else if (enemy->owner->distance < DENKI_REFRESH_DISTANCE) {
        refresh_body_position(enemy->capsule);
        refresh_body_position(enemy->sphere);
    }
}

void animate_denki(Denki *enemy)
{
    if (enemy->owner->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (enemy->animation != enemy->previous_animation) {
        enemy->started = 0;
        enemy->previous_animation = enemy->animation;
        enemy->frame = 0;
    }
    denki_motion_steps[enemy->animation](enemy);
    advance_motion(denki_detail_motion, &enemy->detail_frame, 1, MOTION_LOOP);
}

static inline void start_clip(Denki *enemy, int index)
{
    enemy->motion = denki_motions[index];
    enemy->frame = 0;
    ++enemy->started;
}

void denki_motion_start(Denki *enemy)
{
    if (!enemy->started) {
        start_clip(enemy, DENKI_ANIM_START);
    } else if (advance_motion(enemy->motion, &enemy->frame, 1, MOTION_CLAMP)) {
        enemy->animation = DENKI_ANIM_IDLE;
    }
}

void denki_motion_idle(Denki *enemy)
{
    if (!enemy->started) {
        start_clip(enemy, DENKI_ANIM_IDLE);
    } else {
        advance_motion(enemy->motion, &enemy->frame, 1, MOTION_LOOP);
    }
}

void denki_motion_windup(Denki *enemy)
{
    if (!enemy->started) {
        start_clip(enemy, DENKI_ANIM_WINDUP);
    } else if (advance_motion(enemy->motion, &enemy->frame, 1, MOTION_CLAMP)) {
        enemy->animation = DENKI_ANIM_RELEASE;
    }
}

void denki_motion_release(Denki *enemy)
{
    if (!enemy->started) {
        start_clip(enemy, DENKI_ANIM_RELEASE);
    } else {
        advance_motion(enemy->motion, &enemy->frame, 1, MOTION_LOOP);
    }
}

void denki_motion_reset(Denki *enemy)
{
    if (!enemy->started) {
        start_clip(enemy, DENKI_ANIM_RESET);
    } else if (advance_motion(enemy->motion, &enemy->frame, 1, MOTION_CLAMP)) {
        enemy->animation = DENKI_ANIM_START;
    }
}
