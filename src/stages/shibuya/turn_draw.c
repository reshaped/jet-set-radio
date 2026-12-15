#include "stages/shibuya/turn_prop.h"

void draw_turn_prop(TurnProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        if (prop->state == HIT_MOTION_IDLE) {
            draw_visible_tree_easy(prop->model, stage_distance_limit);
        } else {
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
    }
}

void prepare_turn_prop(TurnProp *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
    place_turn_prop(prop);
    scale_matrix(1, 1, prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (prop->collision) {
        register_group(prop->collision, &prop->hits, prop->task.id);
    }
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_turn_command,
                       (CommandInit)init_turn_command,
                       (CommandCallback)destroy_turn_command,
                       sizeof(PropCommand));
    }
}

void init_turn_command(TurnProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_turn_command(PropCommand *cmd)
{
}

void draw_turn_command(PropCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
