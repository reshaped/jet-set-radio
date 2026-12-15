#include "stages/knock_prop.h"

void draw_knock_prop(KnockProp *prop)
{
    if (in_range_a(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        draw_visible_tree_easy(prop->model, range_a_limit);
    }
}

void prepare_knock_prop(KnockProp *prop)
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
    place_knock_prop(prop);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    if (prop->body) {
        if (prop->state == KNOCK_IDLE && distance < PROP_HIT_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_knock_command,
                       (CommandInit)init_knock_command,
                       (CommandCallback)destroy_knock_command,
                       sizeof(KnockCommand));
    }
}

void init_knock_command(KnockProp *prop, KnockCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
}

void destroy_knock_command(KnockCommand *cmd)
{
}

void draw_knock_command(KnockCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
