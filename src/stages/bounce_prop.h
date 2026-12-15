#ifndef JGR_BOUNCE_PROP_H
#define JGR_BOUNCE_PROP_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    TaskPlacement *scaled;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    int reserved;
    float lod_distance_squared;
    int object_state;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound, sound_id, sound_bank;
    Vec3 velocity;
    Angles spin;
} BounceProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} BounceCommand;

/* at rest the prop registers its body within 30 units of the stage
 * reference. in the air it registers a sphere of radius 0.5 instead. on the
 * way down, a contact pushes it back along the surface normal */
void init_bounce_prop(BounceProp *prop, StageObjectPlacement *placement);
void destroy_bounce_prop(BounceProp *prop);
void update_bounce_prop(BounceProp *prop);
void draw_bounce_prop(BounceProp *prop);
void prepare_bounce_prop(BounceProp *prop);
void init_bounce_command(BounceProp *prop, BounceCommand *cmd);
void destroy_bounce_command(BounceCommand *cmd);
void draw_bounce_command(BounceCommand *cmd);

static inline void place_bounce_prop(BounceProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

/* create a prop for placement, and return its task, or null when no contact
 * prop ID is free. a hit launches the prop along the hitter's heading. the
 * task deletes itself 2 seconds later. destroy clears the placement's task
 * and link. sound is the effect the hit plays, negative for none */
Task *create_bounce_prop(Task *parent, StageObjectPlacement *placement,
                         int sound);

#endif
