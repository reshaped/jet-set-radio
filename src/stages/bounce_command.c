#include "stages/bounce_prop.h"

void init_bounce_command(BounceProp *prop, BounceCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_bounce_command(BounceCommand *cmd)
{
}

void draw_bounce_command(BounceCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
