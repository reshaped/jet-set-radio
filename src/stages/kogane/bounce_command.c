#include "stages/kogane/bounce.h"

void init_stage2_bounce_command(Stage2Bounce *prop, Stage2BounceCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_stage2_bounce_command(Stage2BounceCommand *cmd)
{
}

void draw_stage2_bounce_command(Stage2BounceCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
