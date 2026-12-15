#include "draw/matrix.h"
#include "stages/target_queries.h"
#include "collision/model.h"
#include "task/pool.h"

Vec3 target_query_points[QUERY_LIMIT];
int target_incomplete_only[QUERY_LIMIT];
TargetState **target_results[QUERY_LIMIT];
unsigned target_query_count;
Vec3 target_contacts[CONTACT_LIMIT];
unsigned target_contact_count;
TargetState *target_objects[TARGET_LIMIT];
int *target_hits[TARGET_LIMIT];
unsigned target_object_count;
Vec3 target_reference;
TargetState *volume_target;
int *target_volume_result;
unsigned target_volume_pending;

TargetState *create_standard_target(StageObject *object)
{
    return create_target_instance(object, 0);
}

TargetState *create_alternate_target(StageObject *object)
{
    return create_target_instance(object, 1);
}

void free_if_nonnull(void *ptr)
{
    if (ptr) {
        syFree(ptr);
    }
}

void transform_target(TargetState *state)
{
    unsigned i;
    if (!state) {
        return;
    }
    transform_point(&state->object->center, &state->center);
    transform_vector(&state->object->normal, &state->normal);
    transform_points(state->object->bounds.faces, state->bounds.faces, 6);
    transform_vectors(state->object->bounds.faces + 6, state->bounds.faces + 6,
                      6);
    for (i = 0; i < state->point_count; ++i) {
        transform_point(&state->object->points[i].position,
                        &state->points[i].position);
        state->points[i].fields[0] = state->object->points[i].fields[0];
        state->points[i].fields[1] = state->object->points[i].fields[1];
        state->points[i].fields[2] = state->object->points[i].fields[2];
        state->points[i].fields[3] = state->object->points[i].fields[3];
        state->points[i].radial_facing = state->object->points[i].radial_facing;
    }
    for (i = 0; i < state->volume_count; ++i) {
        transform_points(state->object->volumes[i].bounds.faces,
                         state->volumes[i].bounds.faces, 6);
        transform_vectors(state->object->volumes[i].bounds.faces + 6,
                          state->volumes[i].bounds.faces + 6, 6);
        transform_point(&state->object->volumes[i].position,
                        &state->volumes[i].position);
        state->volumes[i].camera_fov = state->object->volumes[i].camera_fov;
        state->volumes[i].camera_duration =
            state->object->volumes[i].camera_duration;
    }
    njPushMatrixEx();
    njTranslateEx(&state->object->position);
    njRotateEx(&state->object->rotation, 0);
    njScaleEx(&state->object->model_scale);
    njGetMatrix(MATRIX_ARG(state->matrix));
    njPopMatrixEx();
    njPushMatrixEx();
    njGetMatrix(MATRIX_ARG(state->parent_matrix));
    njPopMatrixEx();
}

void refresh_target_paint(TargetState *state)
{
    paint_target_model(state, state->model, state->object->paint);
}

static inline void register_target_query(Vec3 *point, TargetState **result,
                                         int incomplete)
{
    if (target_query_count >= QUERY_LIMIT) {
#ifdef NONMATCHING
        if (result) {
            *result = 0;
        }
        return;
#else
        for (;;) {
        }
#endif
    }
    if (point) {
        unsigned index;
        if (result) {
            *result = 0;
        }
        index = target_query_count;
        *vec_at(target_query_points, index) = *point;
        target_results[index] = result;
        target_incomplete_only[index] = incomplete;
        ++target_query_count;
    }
}

void query_target(Vec3 *point, TargetState **result)
{
    register_target_query(point, result, 0);
}

void query_incomplete_target(Vec3 *point, TargetState **result)
{
    register_target_query(point, result, 1);
}

void add_target_contact(Vec3 *point)
{
    if (point) {
#ifdef NONMATCHING
        if (target_contact_count >= CONTACT_LIMIT) {
            return;
        }
#endif
        *vec_at(target_contacts, target_contact_count) = *point;
        ++target_contact_count;
#ifndef NONMATCHING
        if (target_contact_count >= CONTACT_LIMIT) {
            for (;;) {
            }
        }
#endif
    }
}

void update_target_instance(TargetState *state, int *hit)
{
    if (state) {
        if (hit) {
            *hit = 0;
        }
#ifdef NONMATCHING
        if (target_object_count >= TARGET_LIMIT) {
            return;
        }
#endif
        target_objects[target_object_count] = state;
        target_hits[target_object_count] = hit;
        ++target_object_count;
#ifndef NONMATCHING
        if (target_object_count >= TARGET_LIMIT) {
            for (;;) {
            }
        }
#endif
    }
}

void query_target_volume(Vec3 *reference, TargetState *state, int *result)
{
#ifndef NONMATCHING
    if (target_volume_pending) {
        for (;;) {
        }
    }
#endif
    if (result) {
        *result = -1;
    }
#ifdef NONMATCHING
    if (!reference || target_volume_pending) {
        return;
    }
#endif
    if (state) {
        target_reference = *reference;
        volume_target = state;
        target_volume_result = result;
        target_volume_pending = 1;
    }
}

void copy_target_point(Vec3 *source, Vec3 *point)
{
    *point = *source;
}
