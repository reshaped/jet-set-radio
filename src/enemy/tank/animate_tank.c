#include "enemy/tank/tank.h"
#include "motion/stack.h"

/* from SECOND_FADE_FRAME on, tank->second fades out as fade falls by
 * SECOND_FADE_STEP a tick, to -1 */
#define SECOND_FADE_FRAME 39
#define SECOND_FADE_STEP 0.025F

#ifdef __MWERKS__
#pragma push
#pragma opt_common_subs off

DEFINE_MOTION_FRAME(overlay_frame, Tank, overlay_frame)
#endif

void animate_tank(Tank *tank)
{
    if (tank->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (tank->animation != tank->previous_animation) {
        tank->started = 0;
        tank->previous_animation = tank->animation;
        tank->layer = 0;
        tank->layer_frame = 0;
        tank->frame = 0;
    }
    tank_motion_steps[tank->animation](tank);
    if (tank->first &&
        advance_motion(tank->first, &tank->first_frame, 1, MOTION_CLAMP)) {
        tank->first = 0;
    }
    if (tank->second) {
        if (advance_motion(tank->second, &tank->second_frame, 1,
                           MOTION_CLAMP)) {
            tank->second = 0;
        }
        if (tank->second_frame >= SECOND_FADE_FRAME) {
            tank->fade -= SECOND_FADE_STEP;
            if (tank->fade < -1) {
                tank->fade = -1;
            }
        }
    }
    if (tank->point.flags & TANK_CULLED) {
        return;
    }
    if (tank->layer) {
#ifdef __MWERKS__
        enum { displacement = MEMBER_OFFSET(Tank, layer_frame) };
        register int offset;
        int output_frame;

        push_motion(tank->layer);
        /* clang-format off */
        asm {
            MOV.L displacement, R4
            MOV R4, offset
        }
        /* clang-format on */
        output_frame = 0;
        layer_call()(tank->model, tank->pose, output_frame, tank->motion,
                     tank->frame, *(float *)((char *)tank + offset));
        pop_motion();
#else
        bake_layers(tank->model, tank->pose, 0, tank->motion, tank->frame,
                    tank->layer, tank->layer_frame);
#endif
    } else {
        copy_motion_frame(tank->model, tank->pose, 0, tank->motion,
                          (unsigned)tank->frame);
    }
    if (tank->barrel_yaw) {
        pose_tank_barrel(tank);
    }
    if (tank->overlay != TANK_ANIM_NO_OVERLAY) {
        tank_motion_steps[tank->overlay](tank);
        if (tank->overlay_motion) {
            Motion *pose = tank->pose;
#ifdef __MWERKS__
            push_motion(tank->overlay_motion);
            layer_call()(tank->model, pose, 0, pose, 0, overlay_frame(tank));
            pop_motion();
#else
            bake_layers(tank->model, pose, 0, pose, 0, tank->overlay_motion,
                        tank->overlay_frame);
#endif
        }
    }
    tank->parity = 1 - tank->parity;
}

#ifdef __MWERKS__
#pragma pop
#endif
