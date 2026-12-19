#ifndef JGR_TARGET_INIT_H
#define JGR_TARGET_INIT_H

#include "task/demo_capture.h"
#include "stages/stage_targets.h"
#include "draw/matrix.h"
#include "task/draw.h"
#include "task/pool.h"

#ifdef __MWERKS__
#pragma inline_depth(8)
/* target_anchor_transform's type without its fifth parameter, which
 * push_rotation stacks before the call and pop_rotation drops after it */
typedef void (*AnchorRegisters)(float (*)[4], Vec3 *, Angles *, Vec3 *);
static inline void push_rotation(register Angles *rotation)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L rotation, @-R15
        .set reorder
    }
    /* clang-format on */
}

static inline AnchorRegisters anchor_call(void)
{
    register AnchorRegisters fn;
    /* clang-format off */
    asm { MOV.L target_anchor_transform, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_rotation(void)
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
#endif

static inline void prepare_target(StageTarget *target, StageObject *object)
{
#ifdef NONMATCHING
    target->textures = (unsigned)object->group < CAPTURE_SLOT_COUNT
                           ? *capture_slots[object->group]
                           : 0;
#else
    target->textures = *capture_slots[object->group];
#endif
    target->position.x = object->position.x;
    target->position.y = object->position.y;
    target->position.z = object->position.z;
    target->rotation.x = object->rotation.x;
    target->rotation.y = object->rotation.y;
    target->rotation.z = object->rotation.z;
    target->object = object;
    target->color.alpha = 1;
    target->color.red = 1;
    target->color.green = 0;
    target->color.blue = 0;
    target->frame = 0;
    target->flash_timer = 0;
}

static inline void attach_target(StageTarget *target, StageObject *object)
{
#ifdef NONMATCHING
    if (!target->state) {
        delete_task(&target->task);
        return;
    }
    target->task.flags |= TASK_DEFER_MATRIX;
#endif
    target->anchor = find_target_anchor(&object->position, &object->rotation);
    if (target->anchor) {
        TargetAnchor *anchor;
        float (*mtx)[4];
        Vec3 *pos;
        Angles *rot;

        target->transform = syMalloc(sizeof(target->task.matrix));
        anchor = target->anchor;
        rot = &object->rotation;
#ifdef __MWERKS__
        push_rotation(rot);
#endif
        mtx = target->transform;
        pos = &object->position;
#ifdef __MWERKS__
        anchor_call()(mtx, &anchor->position, &anchor->rotation, pos);
        pop_rotation();
#else
        if (mtx) {
            target_anchor_transform(mtx, &anchor->position, &anchor->rotation,
                                    pos, rot);
        } else {
            target->anchor = 0;
        }
#endif
    } else {
        target->transform = 0;
    }
    njPushMatrixEx();
    njUnitMatrix(0);
    target->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(target->task.matrix));
    njPopMatrixEx();
}

#endif
