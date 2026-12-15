#ifndef JGR_STAGE3_LOOP_H
#define JGR_STAGE3_LOOP_H

#include "stages/motion_prop.h"

enum LoopPropState {
    LOOP_PROP_INIT,
    LOOP_PROP_START,
    LOOP_PROP_PLAY,
    LOOP_PROP_REMOVE
};

typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame;
    CollisionGroup *collision;
    Hit *collision_hits;
    CollisionBody *body;
    Hit *body_hits;
    Stage3Placement *placement;
} Stage3LoopProp;

/* a BENTEN_LOOP placement's prop. its motion poses a collision group from
 * stage3_group3_collision and a body from one fixed model in stage_buffer */
void init_stage3_loop_prop(Stage3LoopProp *prop, Stage3Placement *placement);
void update_stage3_loop_prop(Task *task);
void draw_stage3_loop_prop(Task *task);
void destroy_stage3_loop_prop(Task *task);

/* a BENTEN_BODY_LOOP placement's prop, which has no collision group. its
 * motion poses a body from stage3_group3_collision */
void init_stage3_body_loop(Stage3LoopProp *prop, Stage3Placement *placement);
void update_stage3_body_loop(Task *task);
void draw_stage3_body_loop(Task *task);
void destroy_stage3_body_loop(Task *task);

#endif
