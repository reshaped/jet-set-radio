#ifndef JGR_SCALED_BOUNCE_H
#define JGR_SCALED_BOUNCE_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    TaskPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model;
    TextureList *textures;
    int reserved;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound, sound_id;
    Vec3 velocity;
    Angles spin;
} ScaledBounce;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} ScaledCommand;

/* a hit throws the prop along the hitter's direction, at a speed scaled by
 * the hitter's. it deletes itself a second later. arg is its TaskPlacement */
void init_scaled_bounce(ScaledBounce *prop, void *arg);
void destroy_scaled_bounce(ScaledBounce *prop);
void step_scaled_bounce(ScaledBounce *prop);
void draw_scaled_bounce(ScaledBounce *prop);
void prepare_scaled_bounce(ScaledBounce *prop);
void init_scaled_command(ScaledBounce *prop, ScaledCommand *cmd);
void destroy_scaled_command(ScaledCommand *cmd);
void draw_scaled_command(ScaledCommand *cmd);

static inline void place_scaled_bounce(ScaledBounce *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#endif
