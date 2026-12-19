#include "stages/scaled_bounce.h"

void draw_scaled_bounce(ScaledBounce *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        begin_prop_draw(&prop->task);
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_scaled(prop->model, range_a_limit);
        end_prop_draw(&prop->task);
    }
}

void prepare_scaled_bounce(ScaledBounce *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
#ifdef NONMATCHING
    Task *task = &prop->task;
    task->flags |= PROP_DRAW_FLAGS;
    if (!reuse_prop_matrix(task, prop->state == KNOCK_IDLE)) {
        place_scaled_bounce(prop);
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();
    }
#else
    place_scaled_bounce(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
#endif
    if (prop->body) {
        if (prop->state == KNOCK_IDLE && distance < PROP_HIT_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
#ifndef NONMATCHING
    njPopMatrixEx();
#endif
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_scaled_command,
                       (CommandInit)init_scaled_command,
                       (CommandCallback)destroy_scaled_command,
                       sizeof(ScaledCommand));
    }
}

void init_scaled_command(ScaledBounce *prop, ScaledCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_scaled_command(ScaledCommand *cmd)
{
}

void draw_scaled_command(ScaledCommand *cmd)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
