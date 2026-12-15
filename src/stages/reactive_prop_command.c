#include "stages/reactive_prop.h"

void init_reactive_command(ReactiveProp *prop, ReactiveCommand *cmd)
{
    cmd->model = prop->model;
    cmd->motion = prop->track;
    cmd->textures = prop->textures;
    cmd->frame = prop->frame;
}

void destroy_reactive_command(ReactiveCommand *cmd)
{
}

void draw_reactive_command(ReactiveCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(0x4400);
    njSetTexture(cmd->textures);
    if (cmd->model && cmd->motion) {
        draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
    } else if (cmd->model && cmd->model->child->mesh) {
        njCnkEasyDrawModel(cmd->model->child->mesh);
    }
}
