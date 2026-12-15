#include "stages/reactive_prop.h"

/* the near model draws within 300 units of the camera */
#define NEAR_DISTANCE_SQ 90000.0F

void draw_reactive_prop(ReactiveProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_b(&prop->position)) {
        apply_cell_lighting();
        njControl3D(0x4400);
        njSetTexture(prop->textures);
        /* the anchor and the replay command draw the model chosen here */
        prop->model =
            camera_distance_squared(&prop->position) < NEAR_DISTANCE_SQ
                ? prop->near_model
                : prop->far_model;
        switch (prop->state) {
        case REACTIVE_PLAY_MOTION:
        case REACTIVE_FINISH_MOTION:
            if (prop->model && prop->track) {
                draw_motion(prop->model, prop->track, prop->frame, MESH_EASY);
            }
            break;
        default:
            if (prop->model && prop->model->child->mesh) {
                njCnkEasyDrawModel(prop->model->child->mesh);
            }
            break;
        }
    }
}
