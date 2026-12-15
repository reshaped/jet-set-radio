#include "stages/benten/loop.h"
#include "collision/motion_call.h"

/* under CodeWarrior, the helpers below reach the prop's fields through
 * inline asm, which holds the original's registers and instruction order */
#ifdef __MWERKS__
static inline Hit **hit_list(register Stage3LoopProp *owner,
                             register int offset)
{
    register Hit **hits;
    /* clang-format off */
    asm {
        MOV offset, R3
        MOV owner, hits
        ADD R3, hits
    }
    /* clang-format on */
    return hits;
}

#define HIT_LIST(p, field) hit_list(p, MEMBER_OFFSET(Stage3LoopProp, field))

static inline float *collision_frame(register Stage3LoopProp *prop,
                                     register int offset)
{
    register float *frame;
    /* clang-format off */
    asm {
        MOV prop, R2
        ADD offset, R2
        MOV R2, frame
    }
    /* clang-format on */
    return frame;
}
#define COLLISION_FRAME(p)                                                     \
    (*collision_frame(p, MEMBER_OFFSET(Stage3LoopProp, frame)))

static inline void set_loop_state(register Stage3LoopProp *prop,
                                  register int state, register int offset)
{
    /* clang-format off */
    asm {
        MOV state, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

static inline int loop_frames(register unsigned short count)
{
    register int frames;
    /* clang-format off */
    asm {
        EXTU.W count, R2
        MOV R2, frames
    }
    /* clang-format on */
    return frames;
}

static inline float *play_frame(register Stage3LoopProp *prop,
                                register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV prop, R3
        ADD offset, R3
        MOV R3, field
    }
    /* clang-format on */
    return field;
}

static inline float *queued_frame(register Stage3LoopProp *prop,
                                  register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV offset, R3
        MOV prop, R2
        ADD R3, R2
        MOV R2, field
    }
    /* clang-format on */
    return field;
}

#define QUEUE_FRAME(p) (*queued_frame(p, MEMBER_OFFSET(Stage3LoopProp, frame)))
#define SET_LOOP_STATE(p, value)                                               \
    set_loop_state(p, value, MEMBER_OFFSET(Stage3LoopProp, state))
#define PLAY_FRAME(p) play_frame(p, MEMBER_OFFSET(Stage3LoopProp, frame))
#else
#define HIT_LIST(p, field) (&(p)->field)
#define COLLISION_FRAME(p) ((p)->frame)
#define QUEUE_FRAME(p) ((p)->frame)
#define SET_LOOP_STATE(p, value) ((p)->state = (value))
#define loop_frames(count) (count)
#define PLAY_FRAME(p) (&(p)->frame)
#endif

void UPDATE(Task *task)
{
    Stage3LoopProp *prop = (Stage3LoopProp *)task;
    switch (prop->state) {
    case LOOP_PROP_INIT:
        SET_LOOP_STATE(prop, LOOP_PROP_START);
        break;
    case LOOP_PROP_START:
        SET_LOOP_STATE(prop, LOOP_PROP_PLAY);
        break;
    case LOOP_PROP_PLAY: {
        float *frame = PLAY_FRAME(prop);
        ++*frame;
        if (*frame >= loop_frames(prop->motion->frames) + (-1.0F)) {
            *frame = 0;
        }
        break;
    }
    case LOOP_PROP_REMOVE:
        delete_task(task);
        break;
    }
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njRotateEx(&prop->rotation, 0);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (stage_reference_distance_sq(&prop->position) < ACTIVE_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, prop->motion,
                        QUEUE_FRAME(prop));
#ifndef BODY_ONLY
        REGISTER_MOTION(collision_call, prop->collision, prop->motion,
                        COLLISION_FRAME(prop), HIT_LIST(prop, collision_hits),
                        task->id);
#endif
        REGISTER_MOTION(body_call, prop->body, prop->motion,
                        COLLISION_FRAME(prop), HIT_LIST(prop, body_hits),
                        task->id);
    }
    njPopMatrixEx();
}
