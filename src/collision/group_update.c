#include "collision/registration.h"
#include "collision/model.h"

Vec3 *attachment_positions;

void register_collision_motion(CollisionGroup *group, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
#ifdef NONMATCHING
    if (!begin_registration(group, hits, id)) {
        return;
    }
#endif
    attachment_positions = points;
    if (motion) {
#ifdef NONMATCHING
        if (!transform_collision_motion(group, motion, frame)) {
            return;
        }
#else
        transform_collision_motion(group, motion, frame);
#endif
    } else {
        transform_collision_model(group->model, group->parts, &group->bounds);
    }
#ifndef NONMATCHING
    begin_registration(group, hits, id);
#endif
    set_collision_entry(alloc_group(), group, hits, id);
}

void update_collision_motion(CollisionGroup *group, Motion *motion, float frame,
                             Vec3 *points)
{
    attachment_positions = points;
    if (motion) {
        transform_collision_motion(group, motion, frame);
    } else {
        transform_collision_model(group->model, group->parts, &group->bounds);
    }
}

void register_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points)
{
#ifdef NONMATCHING
    if (!begin_registration(group, hits, id)) {
        return;
    }
#endif
    attachment_positions = points;
    if (track) {
#ifdef NONMATCHING
        if (!transform_collision_track(group, track, frame)) {
            return;
        }
#else
        transform_collision_track(group, track, frame);
#endif
    } else {
        transform_collision_model(group->model, group->parts, &group->bounds);
    }
#ifndef NONMATCHING
    begin_registration(group, hits, id);
#endif
    set_collision_entry(alloc_group(), group, hits, id);
}

void register_group(CollisionGroup *group, Hit **hits, int id)
{
    if (!begin_registration(group, hits, id)) {
        return;
    }
    set_collision_entry(alloc_group(), group, hits, id);
}
