#include "stages/light_prop.h"

void init_light_command(LightProp *prop, LightCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_light_command(LightCommand *cmd)
{
}

void draw_light_command(LightCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
