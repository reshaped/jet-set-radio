#ifndef JGR_STAGE3_TRIGGER_H
#define JGR_STAGE3_TRIGGER_H

#include "stages/motion_prop.h"
#include "sound/ambient_sound.h"

/* a contact prop, a proximity prop or a swing, from a Benten group 3
 * placement */
typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame, timer;
    CollisionBody *body;
    Hit *hits;
    Stage3Placement *placement;
    int sound;
} TriggerProp;

/* the state in which update_contact_prop deletes its task. the swing and the
 * proximity prop reverse their motion in the same state */
enum { CONTACT_PROP_REMOVE = 4 };

/* the swing's local forward axis. at a hit, update_stage3_swing turns it by
 * the swing's yaw. a stage velocity along the turned axis mirrors the swing's
 * motion along z */
extern Vec3 stage3_swing_axis;

#endif
