#include "timing.h"
#include "enemy/squad/enemy_squads.h"
#include "motion/angles.h"
#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "motion/math.h"
#include "enemy/squad/member_effect.h"
#include "enemy/enemy_sound.h"
#include "player/player.h"

/* Player.angle plus ANGLE_HALF_TURN is the skater's heading. MEMBER_AIM_OFFSET
 * adds one of these at random instead: the half turn, less or more
 * 45 degrees */
#define OFFSET_AIM_LESS 0x6000
#define OFFSET_AIM_MORE 0xa000

void member_effect_start(Task *task)
{
    EFFECT(task)->motion = riot_police_part_motions[0];
    EFFECT(task)->overlay = riot_police_part_motions[1];
    EFFECT(task)->overlay_frame = EFFECT(task)->frame = 0;
    EFFECT(task)->flags &= ~ENEMY_HIDDEN;
    EFFECT(task)->state = MEMBER_EFFECT_ADVANCE;
    if (!EFFECT(task)->sound) {
        EFFECT(task)->sound =
            play_enemy_sound(task, &EFFECT(task)->position, 0x1000d);
    }
}

void member_effect_advance(Task *task)
{
    if (EFFECT(task)->motion &&
        advance_motion(EFFECT(task)->motion, &EFFECT(task)->frame, 1,
                       MOTION_CLAMP)) {
        EFFECT(task)->motion = 0;
    }
    if (advance_motion(EFFECT(task)->overlay, &EFFECT(task)->overlay_frame, 1,
                       MOTION_CLAMP)) {
        EFFECT(task)->overlay = 0;
        EFFECT(task)->state = MEMBER_EFFECT_FINISH;
    }
    if (EFFECT(task)->overlay_frame > EFFECT_FADE_FRAME) {
        EFFECT(task)->color.alpha -= EFFECT_FADE_STEP;
    }
}

void member_effect_finish(Task *task)
{
    EFFECT(task)->flags |= ENEMY_HIDDEN;
    delete_task(task);
}

void advance_member_effect(Task *task)
{
    Vec3 dir;
    angles_to_vector(&EFFECT(task)->rotation, &dir);
    EFFECT(task)->position.x += dir.x * EFFECT(task)->speed;
    EFFECT(task)->position.z += dir.z * EFFECT(task)->speed;
}

float member_effect_vertical_speed(float start, float end)
{
    return ((end - start) /
                ((float)MOTION_STEP * (GAME_TICKS_PER_SECOND * 0.5F)) +
            GAME_TICKS_PER_SECOND * 0.25F) *
           MOTION_STEP;
}

#pragma opt_common_subs off
static inline void target_effect(MemberEffect *e, Player *target,
                                 Angles *angles, Vec3 *delta, float offset)
{
    angles_to_vector(angles, delta);
    if (offset) {
        delta->x = delta->x * target->speed * (GAME_TICKS_PER_SECOND * 0.5F) +
                   target->position.x + delta->x * offset - e->position.x;
        delta->y = 0;
        delta->z = delta->z * target->speed * (GAME_TICKS_PER_SECOND * 0.5F) +
                   target->position.z + delta->z * offset - e->position.z;
    } else {
        delta->x = delta->x * target->speed * (GAME_TICKS_PER_SECOND * 0.5F) +
                   target->position.x - e->position.x;
        delta->y = 0;
        delta->z = delta->z * target->speed * (GAME_TICKS_PER_SECOND * 0.5F) +
                   target->position.z - e->position.z;
    }
    aim_toward_vector(&e->rotation, delta, ANGLE_HALF_TURN);
    e->speed = game_sqrt(delta->x * delta->x + delta->z * delta->z) /
               (GAME_TICKS_PER_SECOND * 0.5F);
    e->vertical_speed =
        member_effect_vertical_speed(e->position.y, target->position.y);
}

void target_member_effect(Task *task)
{
    Vec3 delta;
    Player *target = (Player *)find_task(TASK_PLAYER);
    Angles angles = direct_aim_angles;
    angles.y = target->angle + ANGLE_HALF_TURN;
    target_effect(EFFECT(task), target, &angles, &delta, 0);
}

void offset_member_effect(Task *task)
{
    Vec3 delta;
    Player *target = (Player *)find_task(TASK_PLAYER);
    Angles angles = offset_aim_angles;
    if (rand() / RAND_RANGE > 0.5F) {
        angles.y = target->angle + OFFSET_AIM_LESS;
    } else {
        angles.y = target->angle + OFFSET_AIM_MORE;
    }
    target_effect(EFFECT(task), target, &angles, &delta, OFFSET_AIM_DISTANCE);
}

void lead_member_effect(Task *task)
{
    Vec3 delta;
    Player *target = (Player *)find_task(TASK_PLAYER);
    Angles angles = lead_aim_angles;
    angles.y = target->angle + ANGLE_HALF_TURN;
    target_effect(EFFECT(task), target, &angles, &delta, LEAD_AIM_DISTANCE);
}
