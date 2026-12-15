#ifndef JGR_STAGE2_SWING_H
#define JGR_STAGE2_SWING_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    float scale; /* 1, or -1 to mirror the prop along its Z axis */
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    Motion *motion;
    CollisionBody *body;
    Hit *hits;
    float frame, speed;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} SwingProp;

/* set up the prop from placement and the stage_object_ tables at its index.
 * they must point at group 3's, as spawn_stage2_group3 sets them. the prop
 * plays placement->data.motion */
void init_swing_prop(SwingProp *prop, StageObjectPlacement *placement);
void destroy_swing_prop(SwingProp *prop);

/* at rest, a hit swings the prop open and plays its sound. the update turns
 * swing_prop_turn_axis by the prop's yaw. the side of it the hitting body's
 * direction lies on sets scale. the prop holds open until the stage
 * reference is over 65 units away, then swings shut */
void update_swing_prop(SwingProp *prop);
void draw_swing_prop(SwingProp *prop);
void prepare_swing_prop(SwingProp *prop);
void init_swing_command(SwingProp *prop, PropCommand *cmd);
void destroy_swing_command(PropCommand *cmd);
void draw_swing_command(PropCommand *cmd);

static inline void place_swing_prop(SwingProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

/* the axis update_swing_prop turns by the prop's yaw */
extern Vec3 swing_prop_turn_axis;

#endif
