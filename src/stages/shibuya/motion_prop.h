#ifndef JGR_STAGE1_MOTION_PROP_H
#define JGR_STAGE1_MOTION_PROP_H

#include "event/attract.h"
#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
    CollisionBody *body;
    Hit *hits;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} Stage1MotionProp;

/* set up the prop from placement and the stage_object_ tables at its index.
 * they must point at group 4's, as spawn_stage1_group4 sets them. the prop
 * plays placement->data.motion */
void init_stage1_motion_prop(Stage1MotionProp *prop,
                             StageObjectPlacement *placement);

void destroy_stage1_motion_prop(Stage1MotionProp *prop);

/* the skater's hit on the prop at rest plays the motion once. then the prop
 * rests at frame 0 */
void update_stage1_motion_prop(Stage1MotionProp *prop);
void draw_stage1_motion_prop(Stage1MotionProp *prop);
void prepare_stage1_motion_prop(Stage1MotionProp *prop);

void init_stage1_motion_command(Stage1MotionProp *prop, PropCommand *cmd);
void destroy_stage1_motion_command(PropCommand *cmd);
void draw_stage1_motion_command(PropCommand *cmd);

static inline void place_stage1_motion_prop(Stage1MotionProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

#endif
