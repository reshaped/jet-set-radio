#include "stages/shibuya/gate.h"

void draw_stage1_gate(Stage1Swing *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        njCnkEasyDrawMotion(prop->model, prop->track, prop->frame);
    }
}

void prepare_stage1_gate(Stage1Swing *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
    place_stage1_swing(prop);
    if (prop->body) {
        if (prop->state == SWING_IDLE && distance < PROP_HIT_DISTANCE_SQ) {
            register_body(prop->body, &prop->hits, prop->task.id);
        } else {
            prop->hits = 0;
        }
    }

    scale_matrix(1, 1, prop->scale_z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_stage1_gate_command,
                       (CommandInit)init_stage1_gate_command,
                       (CommandCallback)destroy_stage1_gate_command,
                       sizeof(Stage1SwingCommand));
    }
}

void init_stage1_gate_command(Stage1Swing *prop, Stage1SwingCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->track = prop->track;
    cmd->frame = prop->frame;
}

void destroy_stage1_gate_command(Stage1SwingCommand *cmd)
{
}

void draw_stage1_gate_command(Stage1SwingCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawMotion(cmd->model, cmd->track, cmd->frame);
}
