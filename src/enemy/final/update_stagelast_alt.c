#include "stages/models.h"
#include "collision/motion_call.h"
#include "enemy/final/stagelast_alt.h"

#ifdef __MWERKS__
/* drop the word push_points pushed, adding 4 to R15. this is task/stack.h's
 * pop_argument without .set noreorder. the scheduler may then put that write
 * in the delay slot of the branch ending the FINAL_CONTACT arm */
static inline void pop_points(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

static inline CollisionRegisters group_collision_call(void)
{
    register CollisionRegisters fn;
    /* clang-format off */
    asm {
        MOV.L register_collision_motion, R2
        MOV R2, fn
    }
    /* clang-format on */
    return fn;
}
#else
#define group_collision_call register_collision_motion
#endif

void update_stagelast_alt(LastGroup *group)
{
    if (stagelast_phase >= FINAL_PREPARE_CLEAR &&
        !(group->flags & FINAL_ALT_CLEAR)) {
        group->flags |= FINAL_ALT_CLEAR;
        group->collision_motion = stagelast_group_collision_motions[5];
        set_stagelast_matrix(stagelast_joint63);
    }
    /* @bug stagelast_alt_frame_steps has an entry for each phase up to
     * FINAL_PREPARE_CLEAR. from FINAL_CLEAR on, this reads past its end */
    group->frame += stagelast_alt_frame_steps[stagelast_phase];
    if (group->frame >= group->motion->frames) {
        group->frame -= group->motion->frames;
    }
    if (!queue_busy) {
        if (group->flags & FINAL_ALT_CLEAR) {
            REGISTER_MOTION(group_collision_call, group->alternate,
                            group->collision_motion, group->frame, 0,
                            group->task.id);
            motion_matrices(group->model, group->motion, group->frame,
                            stagelast_alt_targets);
        } else if (stagelast_phase == FINAL_CONTACT) {
            if (group->hits && group->hits->id == TASK_PLAYER) {
                stagelast_contact = 1;
            }
#ifdef __MWERKS__
            push_points(0);
            group_collision_call()(group->base, group->collision_motion,
                                   group->frame, &group->hits, group->task.id);
            pop_points();
#else
            register_collision_motion(group->base, group->collision_motion,
                                      group->frame, &group->hits,
                                      group->task.id, 0);
#endif
        } else {
            REGISTER_MOTION(group_collision_call, group->base,
                            group->collision_motion, group->frame, 0,
                            group->task.id);
        }
    }
    group->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(group->task.matrix));
}
