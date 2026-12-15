#ifndef JGR_STAGE2_ONCE_H
#define JGR_STAGE2_ONCE_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    float scale_z; /* 1, or -1 to mirror the prop along its Z axis */
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    Motion *motion;
    float frame, speed;
    CollisionBody *body;
    Hit *hits;
    SoundEffect *sound;
    int reserved;
    int sound_id;
} OnceProp;

void init_mirror_prop(OnceProp *prop, StageObjectPlacement *placement);
void destroy_mirror_prop(OnceProp *prop);
/* a hit plays the prop's motion once from frame 0. the prop then holds its
 * last frame. the update turns stage2_mirror_axis by the prop's yaw. the side
 * of it the hit's normal lies on sets scale_z to 1 or -1. the first hit's
 * data must be a CapsuleHit */
void update_mirror_prop(OnceProp *prop);
void draw_mirror_prop(OnceProp *prop);
void prepare_mirror_prop(OnceProp *prop);

void init_once_prop(OnceProp *prop, StageObjectPlacement *placement);
void destroy_once_prop(OnceProp *prop);
/* a hit plays the prop's motion once at half speed. the prop then holds the
 * motion's last frame */
void update_once_prop(OnceProp *prop);
void draw_once_prop(OnceProp *prop);
void prepare_once_prop(OnceProp *prop);
void init_once_command(OnceProp *prop, PropCommand *cmd);
void destroy_once_command(PropCommand *cmd);
void draw_once_command(PropCommand *cmd);

static inline void place_once_prop(OnceProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

/* the axis update_mirror_prop turns by the prop's yaw */
extern Vec3 stage2_mirror_axis;

#endif
