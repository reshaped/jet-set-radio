#ifndef JGR_MOTION_PROP_H
#define JGR_MOTION_PROP_H

#include "stages/view.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "stages/resources.h"
#include "stages/object_models.h"
#include "collision/body_model.h"
#include "sound/playback.h"

#ifdef NONMATCHING
/* Init can run under the spawner's transform. Cache a fixed placement
 * only after its first update under the stationary parent. A new parent
 * or a moving prop needs a fresh matrix. */
static inline int reuse_stage_matrix(Task *task, int stationary)
{
    unsigned flags = task->flags;
    task->flags = flags | TASK_MATRIX;
    if (!stationary || (flags & TASK_NEW)) {
        task->flags &= ~TASK_AT_REST;
        return 0;
    }
    task->flags |= TASK_AT_REST;
    return flags & TASK_AT_REST;
}

static inline int reuse_prop_matrix(Task *task, int stationary)
{
    return reuse_stage_matrix(task, stationary && task->parent &&
                                        task->parent->id == TASK_STAGE_EFFECTS);
}

/* These props test world coordinates before they need a model matrix.
 * The scheduler still applies the matrix for follow and repeat passes. */
#define PROP_DRAW_FLAGS TASK_DEFER_MATRIX
static inline void begin_prop_draw(Task *task)
{
    if (!task->work) {
        njPushMatrixEx();
        njMultiMatrix(0, MATRIX_ARG(task->matrix));
    }
}

static inline void end_prop_draw(Task *task)
{
    if (!task->work) {
        njPopMatrixEx();
    }
}
#else
#define PROP_DRAW_FLAGS 0
#define begin_prop_draw(task)
#define end_prop_draw(task)
#endif

/* what a falling prop's upward speed loses each thirtieth of a second */
#define PROP_GRAVITY 0.098F
/* the spins a hit gives a thrown prop about X, Y and Z, in 1/65536 turns.
 * a KnockProp and a TrackProp turn by them each tick, and a ScaledBounce
 * each thirtieth of a second */
#define PROP_SPIN_X 300
#define PROP_SPIN_Y 400
#define PROP_SPIN_Z 500

enum BounceState { BOUNCE_IDLE, BOUNCE_AIRBORNE, BOUNCE_FALL, BOUNCE_REMOVE };

enum HitMotionState {
    HIT_MOTION_IDLE,
    HIT_MOTION_PLAY,
    HIT_MOTION_HOLD,
    HIT_MOTION_REMOVE
};

enum SwingState { SWING_IDLE, SWING_OPEN, SWING_HOLD, SWING_CLOSE };

enum KnockState { KNOCK_IDLE, KNOCK_AIRBORNE, KNOCK_REMOVE };

enum TriggerState {
    TRIGGER_START,
    TRIGGER_IDLE,
    TRIGGER_PLAY,
    TRIGGER_HOLD,
    TRIGGER_REVERSE,
    TRIGGER_REMOVE
};

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
} PropCommand;

/* a Bantam Street model ID's impact sound, as play_stage5_effect takes it.
 * the bank is in the high 16 bits, and the sound ID in the low 16 */
unsigned stage5_object_sound(int index);
SoundEffect *play_stage5_effect(Task *parent, unsigned sound, Vec3 *position);
void position_stage5_effect(SoundEffect *effect, Vec3 *position);

#endif
