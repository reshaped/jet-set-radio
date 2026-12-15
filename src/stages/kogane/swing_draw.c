#include "stages/kogane/swing.h"

void draw_swing_prop(SwingProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        if (prop->state == SWING_IDLE) {
            draw_visible_tree_easy(prop->model, stage_distance_limit);
        } else {
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
    }
}

void prepare_swing_prop(SwingProp *prop)
{
    float distance;
    if (prop->far_model) {
        if (camera_distance_squared(&prop->position) <
            prop->lod_distance_squared) {
            prop->model = prop->near_model;
            prop->textures = prop->near_textures;
        } else {
            prop->model = prop->far_model;
            prop->textures = prop->far_textures;
        }
    }

    distance = stage_reference_distance_sq(&prop->position);
    place_swing_prop(prop);
    if (prop->body) {
        if (prop->state == SWING_IDLE && !queue_busy) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    scale_matrix(1, 1, prop->scale);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_swing_command,
                       (CommandInit)init_swing_command,
                       (CommandCallback)destroy_swing_command,
                       sizeof(PropCommand));
    }
}

void init_swing_command(SwingProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_swing_command(PropCommand *cmd)
{
}

void draw_swing_command(PropCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
