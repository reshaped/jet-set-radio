#ifndef JGR_STAGE6_UV_H
#define JGR_STAGE6_UV_H

#include "stages/place56.h"
#include "motion/uv.h"

typedef struct {
    Task task;
    int state, flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    UvAnimation *scroll;
    float frame;
    TaskPlacement *placement;
} Stage6Object;

/* flags are SceneryFlags for the new prop */
/* @bug with no shared ID free, the flags are written through a null
 * pointer */
Task *create_stage6_uv_prop(Task *parent, TaskPlacement *placement, int flags);

#endif
