#include "collision/registration.h"
#include "collision/body_model.h"

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
#ifdef NONMATCHING
    if (!begin_registration(body, hits, id)) {
        return;
    }
#endif
    attachment_positions = points;
    if (motion) {
#ifdef NONMATCHING
        if (!transform_body_motion(body, motion, frame)) {
            return;
        }
#else
        transform_body_motion(body, motion, frame);
#endif
    } else {
        transform_body(body->model, body->parts, &body->bounds);
    }
#ifndef NONMATCHING
    begin_registration(body, hits, id);
#endif
    set_collision_entry(alloc_pair(), body, hits, id);
}

void register_body_track(CollisionBody *body, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points)
{
#ifdef NONMATCHING
    if (!begin_registration(body, hits, id)) {
        return;
    }
#endif
    attachment_positions = points;
    if (track) {
#ifdef NONMATCHING
        if (!transform_body_track(body, track, frame)) {
            return;
        }
#else
        transform_body_track(body, track, frame);
#endif
    } else {
        transform_body(body->model, body->parts, &body->bounds);
    }
#ifndef NONMATCHING
    begin_registration(body, hits, id);
#endif
    set_collision_entry(alloc_pair(), body, hits, id);
}

void register_body(CollisionBody *body, Hit **hits, int id)
{
#ifdef NONMATCHING
    if (!begin_registration(body, hits, id)) {
        return;
    }
#else
    if (hits) {
        *hits = 0;
    }
#endif
    set_collision_entry(alloc_pair(), body, hits, id);
}

void free_body(CollisionBody *body)
{
    syFree(body);
}
