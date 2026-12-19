#include "stages/reactive_prop.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
#include <props.h>
#endif

/* the near model draws within 300 units of the camera */
#define NEAR_DISTANCE_SQ 90000.0F

void draw_reactive_prop(ReactiveProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_b(&prop->position)) {
        apply_cell_lighting();
        njControl3D(0x4400);
        njSetTexture(prop->textures);
#ifdef NONMATCHING
        Model *previous = prop->model;
#endif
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
#if defined(DREAMCAST) && SHINE_SCENERY
            draw_prop_child(prop->model);
#else
            if (prop->model && prop->model->child->mesh) {
                njCnkEasyDrawModel(prop->model->child->mesh);
            }
#endif
            break;
        }
#ifdef NONMATCHING
        /* A culled final draw must keep the last tick's choice. */
        if (port_is_midpoint()) {
            prop->model = previous;
        }
#endif
    }
}
