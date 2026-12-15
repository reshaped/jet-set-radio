#ifndef JGR_MOTION_PROP_H
#define JGR_MOTION_PROP_H

#include "stages/view.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "stages/resources.h"
#include "stages/object_models.h"
#include "collision/body_model.h"
#include "sound/playback.h"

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
