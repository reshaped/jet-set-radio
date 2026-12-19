#include "collision/follow.h"
#include "collision/model.h"

#pragma opt_common_subs off
FollowVolume *create_follow_volume(const FollowShape *shape)
{
#if defined(DREAMCAST) && defined(NONMATCHING)
    FollowVolume *volume =
        allocate_collision_bytes(sizeof(FollowVolume), COLLISION_KIND_follow);
#else
    FollowVolume *volume = syMalloc(sizeof(FollowVolume));
#ifdef NONMATCHING
    if (!volume) {
        return 0;
    }
#endif
#endif
    volume->shape = *shape;
    transform_follow_bounds(&volume->bounds, &volume->shape.bounds);
    transform_point(&volume->shape.center, &volume->center);
    volume->position = volume->center;
    volume->previous = volume->center;
    transform_axes(volume->axes);
    transform_axes(volume->previous_axes);
    return volume;
}

void free_follow_volume(FollowVolume *volume)
{
    syFree(volume);
}

#pragma opt_propagation off
void update_follow_volume(FollowVolume *volume, int *contact)
{
    unsigned i;
    transform_follow_bounds(&volume->bounds, &volume->shape.bounds);
    transform_point(&volume->shape.center, &volume->center);
    volume->previous = volume->position;
    volume->position = volume->center;
    volume->previous_axes[0] = volume->axes[0];
    volume->previous_axes[1] = volume->axes[1];
    volume->previous_axes[2] = volume->axes[2];
    transform_axes(volume->axes);

    if (contact) {
        *contact = 0;
    }
    i = follow_volume_count;
#ifdef NONMATCHING
    if (i >= MAX_FOLLOW_VOLUMES) {
        return;
    }
#endif
    follow_volumes[i] = volume;
    follow_flags[i] = contact;
    ++follow_volume_count;
}

#pragma opt_common_subs on
#pragma opt_propagation on
void register_follow_probe(Vec3 *point, PlayerFollow **result)
{
    if (result) {
        *result = 0;
    }
#ifdef NONMATCHING
    if (!point || follow_probe_count >= MAX_FOLLOW_PROBES) {
        return;
    }
#endif
    follow_probes[follow_probe_count] = point;
    follow_results[follow_probe_count] = result;
    ++follow_probe_count;
}

void transform_follow_bounds(ConvexVolume *destination, ConvexVolume *source)
{
    transform_points(source->faces, destination->faces, VOLUME_FACES);
    transform_vectors(source->faces + VOLUME_FACES,
                      destination->faces + VOLUME_FACES, VOLUME_FACES);
}
