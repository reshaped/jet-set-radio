#include "stages/spawn_call.h"

void spawn_stage5_model(StageSpawn *spawn)
{
    int model = spawn->model;
    int motion = spawn->motion;

    SPAWN_MODELS(model, stage5_group5_models, stage5_group5_alt_models,
                 stage5_group5_motions[motion], stage5_group5_textures,
                 stage5_group5_collision, stage5_group5_alt_collision,
                 stage5_group5_volumes, stage5_group5_sounds, 1, spawn);
}
