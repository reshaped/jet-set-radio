#ifndef JGR_ANIMATED_PROP_H
#define JGR_ANIMATED_PROP_H

#include "stages/motion_prop.h"
#include "stages/kogane/cells.h"

typedef struct {
    Task task;
    Stage2Placement *placement;
    TaskPlacement *scaled;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    Motion *motion;
    float frame;
    CollisionBody *body;
    Hit *hits;
    SoundEffect *sound;
    int reserved_sound, sound_id, sound_bank;
} AnimatedProp;

/* create a prop for placement, and return its task, or null when no shared
 * task ID is free. the skater's hit plays the placement's motion once from
 * its first frame. the prop takes a hit only at rest and within 30 units of
 * the stage reference. sound is the effect a hit plays, negative for none */
Task *create_animated_prop(Task *parent, Stage2Placement *placement, int sound);
/* init and destroy for a scaled placement, whose task the caller creates
 * under a reserved shared ID. the prop keeps one model at every distance. a
 * hit plays effect 1 from BANK_STAGE_SHOT until the caller sets sound_id and
 * sound_bank */
void init_scaled_prop(AnimatedProp *prop, TaskPlacement *placement);
void destroy_scaled_prop(AnimatedProp *prop);
void init_animated_prop(AnimatedProp *prop, Stage2Placement *placement);
void destroy_animated_prop(AnimatedProp *prop);
void update_animated_prop(AnimatedProp *prop);
void draw_animated_prop(AnimatedProp *prop);
void prepare_animated_prop(AnimatedProp *prop);
void init_prop_command(AnimatedProp *prop, PropCommand *cmd);
void destroy_prop_command(PropCommand *cmd);
void draw_prop_command(PropCommand *cmd);

static inline void place_prop(AnimatedProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#endif
