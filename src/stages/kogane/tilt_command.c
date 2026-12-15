#include "stages/kogane/tilt.h"

void init_tilt_command(TiltProp *prop, TiltCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_tilt_command(TiltCommand *cmd)
{
}

void draw_tilt_command(TiltCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
