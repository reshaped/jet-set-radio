/* the command holds its own one-frame copy of the task's pose, which
 * free_reflection_command frees */
#include "player/player_reflection.h"
#include "motion/allocate.h"
#include "motion/mix.h"
#include "task/stack.h"

#ifdef __MWERKS__
/* copy_motion_frame's call, spelled out for CodeWarrior. its fifth argument,
 * index, is pushed by hand. the call goes through a CopyFrameCall, which takes
 * the other four in registers. the stack is popped after it */
typedef int (*CopyFrameCall)(Model *, Motion *, int, Motion *);

static inline CopyFrameCall copy_call(void)
{
    register CopyFrameCall fn;
    /* clang-format off */
    asm {
        MOV.L copy_motion_frame, R0
        MOV R0, fn
    }
    /* clang-format on */
    return fn;
}
#endif

void init_reflection_command(Task *task, Command *command)
{
    REFLECTION_COMMAND(command)->textures = REFLECTION(task)->textures;
    REFLECTION_COMMAND(command)->model = REFLECTION(task)->model;
    REFLECTION_COMMAND(command)->pose = allocate_motion(
        REFLECTION_COMMAND(command)->model, REFLECTION(task)->pose, 1);
#ifdef __MWERKS__
    push_int_argument(0);
    copy_call()(REFLECTION_COMMAND(command)->model,
                REFLECTION_COMMAND(command)->pose, 0, REFLECTION(task)->pose);
    pop_argument();
#else
    copy_motion_frame(REFLECTION_COMMAND(command)->model,
                      REFLECTION_COMMAND(command)->pose, 0,
                      REFLECTION(task)->pose, 0);
#endif
}
