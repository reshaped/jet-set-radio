#ifndef JGR_STAGE5_GATE_H
#define JGR_STAGE5_GATE_H

#include "stages/motion_prop.h"

/* the collision models of a gate's front and back triggers, at fixed
 * addresses in stage_buffer */
extern CollisionModel stage5_gate_front, stage5_gate_back;

typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    Motion *motion;
    float frame, timer;
    CollisionBody *body;
    CollisionGroup *front, *back;
    Hit *hits, *front_hits, *back_hits;
    TaskPlacement *placement;
    unsigned sound;
    SoundEffect *effect;
} Stage5Gate;

typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    Motion *motion;
    float frame, timer;
    CollisionBody *body;
    Hit *hits;
    TaskPlacement *placement;
    unsigned sound;
} Stage5Barrier;

#endif
