/* the includer typedefs ActiveProp and PropCommandData, and defines:
 * - PREPARE, the function's name, and CALLBACK(name), its command's
 *   callbacks
 * - DRAW_DISTANCE_SQ, the reach of the draw command
 * - for a bouncing prop, CHECK_BODY(distance), true where its body
 *   registers, and SPHERE_MASK, its sphere's mask
 * - REUSE_PLACEMENT if TASK_AT_REST can reuse a placed body
 * - for a tilt prop, TILT_PROP and BODY_DISTANCE_SQ, the reach of its body
 * it may define SINGLE_MODEL to skip the switch between near_model and
 * far_model. distance and each _DISTANCE_SQ are squared distances from the
 * stage reference */
#include "stages/prop_transform.h"

void PREPARE(ActiveProp *prop)
{
    float distance;
#ifndef SINGLE_MODEL
    if (prop->far_model) {
        float camera = camera_distance_squared(&prop->position);
        if (camera < LOD_DISTANCE_SQUARED(prop)) {
            SET_MODEL(prop, near_model);
            SET_TEXTURES(prop, near_textures);
        } else {
            SET_MODEL(prop, far_model);
            SET_TEXTURES(prop, far_textures);
        }
    }
#endif
    distance = stage_reference_distance_sq(&prop->position);
#ifdef REUSE_PLACEMENT
    if (prop->task.flags & TASK_AT_REST) {
        prop->task.flags |= TASK_MATRIX;
    } else
#endif
    {
        njPushMatrixEx();
        {
#ifdef TILT_PROP
            float z = prop->position.z;
#else
            float z = POSITION_Z(prop);
#endif
            float y = read_y(&prop->position.y);
            float x = read_x(&prop->position.x);
            translate(x, y, z);
        }
        rotate_xyz()(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
#ifndef TILT_PROP
        {
            float z = read_z(&prop->scale.z);
            float y = read_y(&prop->scale.y);
            float x = read_x(&prop->scale.x);
            scale_matrix(x, y, z);
        }
#endif
        prop->task.flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(prop->task.matrix));
#ifdef REUSE_PLACEMENT
        /* register_body uses bounds built at placement. Only a tilt prop's
         * collision track needs the transform on the stack. */
        njPopMatrixEx();
#endif
    }
#ifdef TILT_PROP
    {
        CollisionGroup *body = prop->body;
        if (body) {
            if (distance < BODY_DISTANCE_SQ) {
                register_collision_track(body, 0, 0, &prop->hits, prop->task.id,
                                         0);
            } else {
                CLEAR_LIST(prop, hits);
            }
        }
    }
#else
    if (prop->state == BOUNCE_IDLE) {
        if (prop->body) {
            if (CHECK_BODY(distance)) {
                register_body(prop->body, &prop->hits, prop->task.id);
            } else {
                CLEAR_LIST(prop, hits);
            }
        }
        CLEAR_LIST(prop, contacts);
    } else if (prop->state == BOUNCE_AIRBORNE) {
        float z;
        Sphere *sphere;
        prop->bounds.center.x = prop->position.x;
        set_center_y(&prop->bounds.center.y, prop->position.y);
        z = LOAD_Z(prop);
        SET_CENTER_Z(prop, z);
        sphere = prop->sphere;
        if (sphere) {
            register_sphere(sphere, &prop->bounds, &prop->contacts,
                            prop->task.id, SPHERE_MASK);
        }
        CLEAR_LIST(prop, hits);
    }
#endif
#ifndef REUSE_PLACEMENT
    njPopMatrixEx();
#endif
    if (distance < DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)CALLBACK(draw),
                       (CommandInit)CALLBACK(init),
                       (CommandCallback)CALLBACK(destroy),
                       sizeof(PropCommandData));
    }
}
