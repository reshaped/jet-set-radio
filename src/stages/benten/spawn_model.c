#include "stages/spawn_call.h"

void spawn_stage3_model(StageSpawn *spawn)
{
    int model = spawn->model;
    int motion = spawn->motion;

    SPAWN_MODELS(model, stage3_group6_models, stage3_group6_alt_models,
                 stage3_group6_motions[motion], stage3_group6_textures,
                 stage3_group6_collision, stage3_group6_alt_collision,
                 stage3_group6_volumes, stage3_group6_sounds, 1, spawn);
}
