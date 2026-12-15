#include "stages/spawn_call.h"

/* the length of each stage1_group6_ table that model indexes */
#define GROUP6_MODEL_COUNT 9

void spawn_stage1_model(StageSpawn *spawn)
{
    unsigned model = spawn->model;
    int motion = spawn->motion;

    if (model < GROUP6_MODEL_COUNT) {
        SPAWN_MODELS(model, stage1_group6_models, stage1_group6_alt_models,
                     stage1_group6_motions[motion], stage1_group6_textures,
                     stage1_group6_collision, stage1_group6_alt_collision,
                     stage1_group6_volumes, stage1_group6_sounds, 0, spawn);
    }
}
