#include "stages/spawn_task.h"
#include "stages/stage_targets.h"
#include "collision/motion_call.h"

/* a squared distance from the stage reference. the group and the follow
 * volume track the motion within 110 units */
#define GROUP_DISTANCE_SQ 12100.0F
/* the near model draws within 300 units of the camera */
#define NEAR_DISTANCE_SQ 90000.0F

/* under CodeWarrior, the field accessors below are asm blocks in the
 * registers the original uses. the other arm spells each in C */
#ifdef __MWERKS__
static inline float *spawn_frame(register SpawnTask *child,
                                 register unsigned offset)
{
    register float *frame;
    /* clang-format off */
    asm {
        MOV child, R2
        MOV offset, R3
        ADD R3, R2
        MOV R2, frame
    }
    /* clang-format on */
    return frame;
}

static inline Hit **spawn_hits(register SpawnTask *child,
                               register unsigned offset)
{
    register Hit **hits;
    /* clang-format off */
    asm {
        MOV offset, R3
        MOV child, hits
        ADD R3, hits
    }
    /* clang-format on */
    return hits;
}

static inline void select_model(register SpawnTask *child,
                                register unsigned offset, register Model *model)
{
    /* clang-format off */
    asm {
        MOV model, R2
        MOV offset, R0
        MOV.L R2, @(R0,child)
    }
    /* clang-format on */
}

#define SPAWN_FRAME(p) (*spawn_frame(p, MEMBER_OFFSET(SpawnTask, frame)))
#define SPAWN_HITS(p) spawn_hits(p, MEMBER_OFFSET(SpawnTask, hits))
#define SELECT_MODEL(p, value)                                                 \
    select_model(p, MEMBER_OFFSET(SpawnTask, model), value)
#else
#define SPAWN_FRAME(p) ((p)->frame)
#define SPAWN_HITS(p) (&(p)->hits)
#define SELECT_MODEL(p, value) ((p)->model = (value))
#endif

void prepare_stage_spawn(SpawnTask *child)
{
    CollisionBody *body;
    CollisionGroup *group;
    float distance = stage_reference_distance_sq(&child->position);

    njPushMatrixEx();
    child->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(child->task.matrix));
    body = child->body;
    if (body) {
        REGISTER_MOTION(body_track_call, body, child->motion,
                        SPAWN_FRAME(child), SPAWN_HITS(child), child->task.id);
    }
    if (distance < GROUP_DISTANCE_SQ) {
        group = child->group;
        if (group) {
            REGISTER_MOTION(collision_track_call, group, child->motion,
                            SPAWN_FRAME(child), SPAWN_HITS(child),
                            child->task.id);
        }
        njTranslateEx(&child->position);
        njRotateEx(&child->rotation, 0);
        if (child->volume) {
            update_follow_volume(child->volume, 0);
        }
    }
    if (child->spawn->register_contact) {
        add_target_contact(&child->position);
    }
    njPopMatrixEx();

    SELECT_MODEL(child,
                 camera_distance_squared(&child->position) < NEAR_DISTANCE_SQ
                     ? child->near_model
                     : child->far_model);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&child->task, (CommandCallback)draw_spawn_command,
                       (CommandInit)init_spawn_command,
                       (CommandCallback)destroy_spawn_command,
                       sizeof(SpawnCommand));
    }
}
