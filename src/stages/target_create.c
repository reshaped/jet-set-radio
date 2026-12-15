#include "stages/stage_targets.h"
#include "task/pool.h"

#pragma opt_propagation off
TargetState *create_target_instance(StageObject *object, int alternate)
{
    TargetState *state;
    unsigned size = 0;
    char *cursor;
    unsigned state_size = sizeof(TargetState);
    unsigned volume_count;

    size += state_size;
#ifdef NONMATCHING
    if (!object || (object->point_count && !object->points) ||
        (object->volume_count && !object->volumes) ||
        object->point_count > (~0U - size) / sizeof(TargetPoint)) {
        return 0;
    }
#endif
    size += sizeof(TargetPoint) * object->point_count;
    volume_count = object->volume_count;
#ifdef NONMATCHING
    if (volume_count > (~0U - size) / sizeof(TargetVolume)) {
        return 0;
    }
#endif
    size += volume_count * sizeof(TargetVolume);
    size_target_model(object->model, &size);
#ifdef NONMATCHING
    if (!size) {
        return 0;
    }
#endif
    cursor = syMalloc(size);
#ifdef NONMATCHING
    if (!cursor) {
        return 0;
    }
#endif
    state = (TargetState *)cursor;
    cursor += sizeof(TargetState);
    state->object = object;
    /* @bug the original leaves flashing as syMalloc found it */
#ifdef NONMATCHING
    state->flashing = 0;
#endif
    state->stroke = 0;
    state->progress = 0;
    state->completed = 0;
    state->spray_started = 0;
    state->active = 0;
    if (object->point_count) {
        state->points = (TargetPoint *)cursor;
        cursor += sizeof(TargetPoint) * object->point_count;
        state->point_count = object->point_count;
    } else {
        state->points = 0;
        state->point_count = 0;
    }
    if (object->volume_count) {
        unsigned volume_size;
        state->volumes = (TargetVolume *)cursor;
        volume_size = sizeof(TargetVolume) * object->volume_count;
        cursor += volume_size;
        state->volume_count = object->volume_count;
    } else {
        state->volumes = 0;
        state->volume_count = 0;
    }
    state->model = 0;
    state->model = copy_target_model(object->model, &cursor);
    transform_target(state);
    state->alternate = alternate;
    refresh_target_paint(state);
    return state;
}
