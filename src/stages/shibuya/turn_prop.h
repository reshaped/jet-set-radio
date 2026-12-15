#ifndef JGR_STAGE1_TURN_PROP_H
#define JGR_STAGE1_TURN_PROP_H

#include "stages/motion_prop.h"

/* the turn prop plays its placement's motion once when the skater hits it
 * while moving across its axis. a hit from either side plays the same
 * motion */
typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    /* init_turn_prop and update_turn_prop only ever set scale to 1, so
     * prepare_turn_prop's scale_matrix never scales */
    float scale;
    Model *model;
    TextureList *textures;
    Motion *motion;
    CollisionGroup *collision;
    Hit *hits;
    float frame;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} TurnProp;

void init_turn_prop(TurnProp *prop, StageObjectPlacement *placement);
void destroy_turn_prop(TurnProp *prop);
void update_turn_prop(TurnProp *prop);
void draw_turn_prop(TurnProp *prop);
void prepare_turn_prop(TurnProp *prop);
void init_turn_command(TurnProp *prop, PropCommand *cmd);
void destroy_turn_command(PropCommand *cmd);
void draw_turn_command(PropCommand *cmd);

static inline void place_turn_prop(TurnProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

/* the turn prop's axis in its own space, -X. update_turn_prop rotates it by
 * the prop's yaw alone */
extern Vec3 stage1_turn_axis;

#endif
