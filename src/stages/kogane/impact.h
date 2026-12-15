#ifndef JGR_STAGE2_IMPACT_H
#define JGR_STAGE2_IMPACT_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation, rotation_step;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    int reserved;
    CollisionBody *body;
    Hit *hits;
    float ticks;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} ImpactProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} ImpactCommand;

void init_impact_prop(ImpactProp *prop, StageObjectPlacement *placement);
void destroy_impact_prop(ImpactProp *prop);
/* a hit from the skater swings rotation.x and plays the prop's sound. the
 * update turns impact_axis by the prop's yaw. the skater's XZ velocity across
 * that axis must be over the cosine of 30 degrees. nothing normalizes the
 * velocity, so this bounds a speed, not the hit's angle. the side of the axis
 * the skater comes from picks the swing's sign. the prop holds the angle the
 * swing reaches */
void update_impact_prop(ImpactProp *prop);
void draw_impact_prop(ImpactProp *prop);
void prepare_impact_prop(ImpactProp *prop);
void init_impact_prop_command(ImpactProp *prop, ImpactCommand *cmd);
void destroy_impact_prop_command(ImpactCommand *cmd);
void draw_impact_prop_command(ImpactCommand *cmd);

static inline void place_impact_prop(ImpactProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

/* the axis update_impact_prop turns by the prop's yaw */
extern Vec3 impact_axis;

#endif
