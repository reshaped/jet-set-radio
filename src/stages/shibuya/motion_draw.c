#include "stages/shibuya/motion_prop.h"

void draw_stage1_motion_prop(Stage1MotionProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        begin_prop_draw(&prop->task);
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        if (prop->state == HIT_MOTION_IDLE) {
            draw_visible_tree_easy(prop->model, stage_distance_limit);
        } else {
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
        end_prop_draw(&prop->task);
    }
}

void prepare_stage1_motion_prop(Stage1MotionProp *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
#ifdef NONMATCHING
    /* A hit animates the model. Its placement and collision body stay put. */
    if (!reuse_prop_matrix(&prop->task, 1)) {
        place_stage1_motion_prop(prop);
        njGetMatrix(MATRIX_ARG(prop->task.matrix));
        njPopMatrixEx();
    }
#else
    place_stage1_motion_prop(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
#endif
    if (prop->body) {
        if (prop->state == HIT_MOTION_IDLE && distance < PROP_HIT_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
#ifndef NONMATCHING
    njPopMatrixEx();
#endif
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_stage1_motion_command,
                       (CommandInit)init_stage1_motion_command,
                       (CommandCallback)destroy_stage1_motion_command,
                       sizeof(PropCommand));
    }
}

void init_stage1_motion_command(Stage1MotionProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_stage1_motion_command(PropCommand *cmd)
{
}

void draw_stage1_motion_command(PropCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
