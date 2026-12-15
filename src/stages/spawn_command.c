#include "stages/spawn_task.h"

void init_spawn_command(SpawnTask *child, SpawnCommand *command)
{
    command->textures = child->textures;
    command->model = child->model;
    command->motion = child->motion;
    command->frame = child->frame;
}

void destroy_spawn_command(SpawnCommand *command)
{
    (void)command;
}

void draw_spawn_command(SpawnCommand *command)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(command->textures);
    draw_key_motion(command->model, command->motion, command->frame);
}
