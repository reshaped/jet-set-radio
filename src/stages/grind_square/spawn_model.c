#include "stages/spawn_call.h"

void spawn_stage6_model(StageSpawn *spawn)
{
    int model = spawn->model;
    int motion = spawn->motion;

    SPAWN_MODELS(model, stage6_group4_models, stage6_group4_alt_models,
                 stage6_group4_motions[motion], stage6_group4_textures,
                 stage6_group4_collision, stage6_group4_alt_collision,
                 stage6_group4_volumes, stage6_group4_sounds, 1, spawn);
}
