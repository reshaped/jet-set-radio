#include "enemy/enemy_variant.h"
#include "motion/stack.h"

#ifdef __MWERKS__
/* return VEHICLE(task)->turn_frame as DEFINE_MOTION_FRAME would, but in asm
 * that keeps the original's registers. the original copies task to owner
 * directly, and loads the displacement through R4, not R3 */
static inline float read_turn_frame(register Task *task)
{
    enum { displacement = MEMBER_OFFSET(Vehicle, turn_frame) };
    register Task *owner;
    register int offset;
    /* clang-format off */
    asm {
        MOV task, owner
        MOV.L displacement, R4
        MOV R4, offset
    }
    /* clang-format on */
    return *(float *)((char *)owner + offset);
}
#endif

void animate_vehicle(Task *task)
{
    if (VEHICLE(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }

    if (VEHICLE(task)->state != VEHICLE(task)->last_state) {
        VEHICLE(task)->started = 0;
        VEHICLE(task)->last_state = VEHICLE(task)->state;
        VEHICLE(task)->turn = 0;
        VEHICLE(task)->turn_frame = 0;
        VEHICLE(task)->frame = 0;
        VEHICLE(task)->turn = 0;
    }
    VEHICLE(task)->states[VEHICLE(task)->state](task);

    if (VEHICLE(task)->turn) {
#ifdef __MWERKS__
        push_motion(VEHICLE(task)->turn);
        ((LayerRegisters)bake_layers)(
            VEHICLE(task)->model, VEHICLE(task)->base, 0, VEHICLE(task)->motion,
            VEHICLE(task)->frame, read_turn_frame(task));
        pop_motion();
#else
        bake_layers(VEHICLE(task)->model, VEHICLE(task)->base, 0,
                    VEHICLE(task)->motion, VEHICLE(task)->frame,
                    VEHICLE(task)->turn, VEHICLE(task)->turn_frame);
#endif
    } else {
        copy_motion_frame(VEHICLE(task)->model, VEHICLE(task)->base, 0,
                          VEHICLE(task)->motion,
                          (unsigned)VEHICLE(task)->frame);
    }
}
