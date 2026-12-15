#ifndef JGR_FLYING_PROP_H
#define JGR_FLYING_PROP_H

#include "stages/motion_prop.h"
#include "effect/effect_motion.h"

enum FlyingPropState { FLYING_PROP_IDLE, FLYING_PROP_FLY };

typedef struct {
    Task task;
    TaskPlacement *placement;
    int state;
    EffectMotion effect;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
    CollisionBody *body;
    Hit *hits;
    unsigned timer;
    int reserved[2], sound_id;
    Vec3 velocity;
    Angles spin;
} FlyingProp;

/* arg is the prop's TaskPlacement, kept until destroy_flying_prop clears its
 * task. the placement's index selects the model, textures and collision.
 * BENTEN_FLYING_A to C and BENTEN_CONTACT_A have motions of their own. any
 * other index plays the placement's motion */
void init_flying_prop(FlyingProp *prop, void *arg);
void destroy_flying_prop(Task *task);
/* any hit starts the flight. only the skater's hit throws the prop, and any
 * other lets it fall. the prop is deleted 1.5 seconds into the flight */
void update_flying_prop(Task *task);
void draw_flying_prop(FlyingProp *prop);
void prepare_flying_prop(FlyingProp *prop);

#endif
