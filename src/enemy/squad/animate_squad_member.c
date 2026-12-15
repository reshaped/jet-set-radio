#include "timing.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/squad_member.h"
#include "motion/add.h"
#include "motion/stack.h"
#include "task/stack.h"

#ifdef __MWERKS__
static inline LayerRegisters additive_call(void)
{
    register LayerRegisters fn;
    /* clang-format off */
    asm { MOV.L bake_additive, fn }
    /* clang-format on */
    return fn;
}
#endif

void animate_squad_member(SquadMember *member)
{
    if (member->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (member->animation != member->previous_animation) {
        member->animation_started = 0;
        member->previous_animation = member->animation;
        member->additive_motion = 0;
    }
    if (member->overlay != member->previous_overlay) {
        member->overlay_started = 0;
        member->previous_overlay = member->overlay;
    }
    if (member->overlay < STANCE_ANIM_BASE_START ||
        member->overlay > STANCE_ANIM_BASE_FINISH) {
        squad_animations[member->animation](member);
    }
    if (member->overlay != STANCE_ANIM_NO_OVERLAY) {
        squad_animations[member->overlay](member);
    }

    if (member->overlay_motion) {
#ifdef __MWERKS__
        enum { displacement = MEMBER_OFFSET(SquadMember, overlay_frame) };
        register int offset;
        int output_frame;

        push_motion(member->overlay_motion);
        /* clang-format off */
        asm {
            MOV.L displacement, R4
            MOV R4, offset
        }
        /* clang-format on */
        output_frame = 0;
        layer_call()(member->model, member->pose, output_frame, member->motion,
                     member->frame, *(float *)((char *)member + offset));
        pop_motion();
#else
        bake_layers(member->model, member->pose, 0, member->motion,
                    member->frame, member->overlay_motion,
                    member->overlay_frame);
#endif
    } else {
        copy_motion_frame(member->model, member->pose, 0, member->motion,
                          member->frame);
    }
    if (member->additive_motion) {
        Motion *pose = member->pose;
#ifdef __MWERKS__
        int offset = MEMBER_OFFSET(SquadMember, additive_frame);
        push_motion(member->additive_motion);
        additive_call()(member->model, pose, 0, pose, 0,
                        *(float *)((char *)member + offset));
        pop_argument();
#else
        bake_additive(member->model, pose, 0, pose, 0, member->additive_motion,
                      member->additive_frame);
#endif
        advance_motion(member->additive_motion, &member->additive_frame, 1.0F,
                       MOTION_LOOP);
    }
    if (member->part_motion) {
        if (member->part_motion != rocket_part_motions[2] &&
            member->point.speed - member->previous_speed >
                (1.66666663F * MOTION_STEP)) {
            member->part_motion = rocket_part_motions[2];
            member->part_frame = 0.0F;
        }
        if (advance_motion(member->part_motion, &member->part_frame, 1.0F,
                           MOTION_CLAMP)) {
            member->part_motion = rocket_part_motions[0];
            member->part_frame = 0.0F;
        }
    }
}
