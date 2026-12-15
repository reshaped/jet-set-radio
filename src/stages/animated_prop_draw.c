/* the resting model and the moving pose both draw under the task matrix that
 * prepare stores. the queued command keeps the pose for replay */
#include "stages/animated_prop.h"

void draw_animated_prop(AnimatedProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        if (prop->state == HIT_MOTION_IDLE) {
            draw_visible_tree_easy(prop->model, range_a_limit);
        } else {
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
    }
}

void prepare_animated_prop(AnimatedProp *prop)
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
    place_prop(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (prop->body) {
        if (prop->state == HIT_MOTION_IDLE && distance < PROP_HIT_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_prop_command,
                       (CommandInit)init_prop_command,
                       (CommandCallback)destroy_prop_command,
                       sizeof(PropCommand));
    }
}

void init_prop_command(AnimatedProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_prop_command(PropCommand *cmd)
{
}

void draw_prop_command(PropCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
