#ifndef JGR_LOD_PROP_H
#define JGR_LOD_PROP_H

#include "stages/draw.h"
#include "stages/object_models.h"

typedef struct {
    Task task;
    int state;
    unsigned flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures, *lod_textures;
    Model *model, *lod_model;
    Motion *motion;
    float frame;
    TaskPlacement *placement;
} LodProp;

Task *create_flagged_lod_prop(Task *parent, TaskPlacement *placement,
                              int flags);

#endif
