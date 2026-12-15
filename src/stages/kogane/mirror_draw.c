#include "stages/kogane/once.h"

/* the prop queues its draw for replay within 200 units of the stage
 * reference */
#define QUEUE_DISTANCE_SQ 40000.0F

void init_mirror_command(OnceProp *prop, PropCommand *cmd);
void destroy_mirror_command(PropCommand *cmd);
void draw_mirror_command(PropCommand *cmd);

void draw_mirror_prop(OnceProp *prop)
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

void prepare_mirror_prop(OnceProp *prop)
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
    place_once_prop(prop);
    if (prop->body) {
        if (prop->state == HIT_MOTION_IDLE && !queue_busy) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    scale_matrix(1, 1, prop->scale_z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrixEx();
    if (distance < QUEUE_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_mirror_command,
                       (CommandInit)init_mirror_command,
                       (CommandCallback)destroy_mirror_command,
                       sizeof(PropCommand));
    }
}

void init_mirror_command(OnceProp *prop, PropCommand *cmd)
{
    cmd->model = prop->near_model;
    cmd->textures = prop->near_textures;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_mirror_command(PropCommand *cmd)
{
}

void draw_mirror_command(PropCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
