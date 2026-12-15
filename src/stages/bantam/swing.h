#ifndef JGR_STAGE5_SWING_H
#define JGR_STAGE5_SWING_H

#include "draw/material.h"
#include "stages/motion_prop.h"

typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    Motion *motion;
    float frame;
    CollisionBody *body;
    Hit *hits;
    TaskPlacement *placement;
    unsigned sound;
    /* the offset draw_stage5_swing adds to the model's materials once the
     * swing fades. its alpha falls from 0 to -1 in a second */
    NinjaMaterial color;
} Stage5Swing;

/* advance_prop ends a swing's motion in TRIGGER_HOLD, and the swing fades
 * from there */
enum { SWING_FADE = TRIGGER_HOLD, SWING_REMOVE };

#endif
