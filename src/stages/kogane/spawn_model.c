#include "stages/spawn_call.h"

void spawn_stage2_model(StageSpawn *spawn)
{
    int model = spawn->model;
    int motion = spawn->motion;
    Model *object = stage2_group5_models[model];

    CALL_STAGE_SPAWN(direct_spawn_factory, object, object,
                     stage2_group5_motions[motion],
                     stage2_group5_textures[model], 0,
                     stage2_group5_collision[model], 0, 1, 0, spawn);
}
