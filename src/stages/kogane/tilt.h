#ifndef JGR_STAGE2_TILT_H
#define JGR_STAGE2_TILT_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Angles step;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    int reserved;
    CollisionGroup *body;
    Hit *hits;
    float ticks;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} TiltProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} TiltCommand;

/* set up the prop from arg, its StageObjectPlacement, and the stage_object_
 * tables at arg's index. they must point at group 3's, as
 * spawn_stage2_group3 sets them */
void init_tilt_prop(TiltProp *prop, void *arg);
void destroy_tilt_prop(TiltProp *prop);

/* a hit from the skater above a minimum speed tilts rotation.x. the update
 * turns stage2_tilt_axis by the prop's yaw. the skater's XZ velocity across
 * that axis must be over the cosine of 30 degrees. nothing normalizes the
 * velocity, so this bounds a speed, not the hit's angle. the side of the axis
 * the skater comes from picks the tilt's sign. the prop holds the angle the
 * tilt reaches */
void update_tilt_prop(TiltProp *prop);
void draw_tilt_prop(TiltProp *prop);
void prepare_tilt_prop(TiltProp *prop);
void init_tilt_command(TiltProp *prop, TiltCommand *cmd);
void destroy_tilt_command(TiltCommand *cmd);
void draw_tilt_command(TiltCommand *cmd);

/* the axis update_tilt_prop turns by the prop's yaw */
extern Vec3 stage2_tilt_axis;

#endif
