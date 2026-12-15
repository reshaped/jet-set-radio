#include "collision/motion.h"

typedef void (*CollisionPartWalker)(CollisionModel *, CollisionPart **,
                                    Bounds *, MotionState *);

void walk_collision_rotation(CollisionModel *node, CollisionPart **part,
                             Bounds *bounds, MotionState *state);
void walk_collision_short_rotation(CollisionModel *node, CollisionPart **part,
                                   Bounds *bounds, MotionState *state);

/* a MOTION_QUATERNION clip walks as MOTION_ANGLES: its keys are read as
 * Angles */
CollisionPartWalker collision_walkers[MOTION_FORMAT_COUNT] = {
    walk_collision_rotation, walk_collision_rotation,
    walk_collision_short_rotation};

int transform_collision_motion(CollisionGroup *group, Motion *motion,
                               float frame)
{
    MotionState state;
    CollisionPart *part;
    int format;

#ifdef NONMATCHING
    if (!motion || !motion->tracks ||
        !collision_frame(&frame, motion->frames)) {
        return 0;
    }
    format = motion_format(motion->index);
    if (format < 0) {
        return 0;
    }
    group->bounds.min.x = UNSET_BOUND;
#else
    group->bounds.min.x = UNSET_BOUND;
    format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    part = group->parts;
    collision_walkers[format](group->model, &part, &group->bounds, &state);
    return 1;
}

void animate_collision_part(CollisionModel *node, CollisionPart *part,
                            Bounds *bounds)
{
    MovingGeometry *geometry;
    Geometry *source;
    Vec3 origin = {0, 0, 0};

    if (bounds->min.x == UNSET_BOUND) {
        njCalcPoint(0, &origin, &bounds->min);
        bounds->max = bounds->min;
    }
    switch (node->type) {
    case COLLISION_MESH:
        geometry = part->geometry;
        source = node->shape;
        if (geometry->current_vertex_buffer) {
            njCalcPoints(0, source->vertices, geometry->vertices[0],
                         geometry->vertex_count);
            geometry->current_vertex_buffer = 0;
        } else {
            njCalcPoints(0, source->vertices, geometry->vertices[1],
                         geometry->vertex_count);
            geometry->current_vertex_buffer = 1;
        }
        bound_moving_geometry(bounds, geometry);
        break;
    case COLLISION_TRANSFORM:
        break;
    default:
        for (;;) {
        }
    }
    transform_attachments(node->attachments);
}

void walk_collision_rotation(CollisionModel *node, CollisionPart **part,
                             Bounds *bounds, MotionState *state)
{
    while (node) {
        Vec3 *position = state->track->positions;
        Angles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        collision_position(node, position, state);
        collision_rotation(node, rotation, state);
        collision_scale(node, scale, state);
        animate_collision_part(node, *part, bounds);
        ++state->track;
        ++*part;
        if (node->child) {
            walk_collision_rotation(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_collision_short_rotation(CollisionModel *node, CollisionPart **part,
                                   Bounds *bounds, MotionState *state)
{
    while (node) {
        Vec3 *position = state->track->positions;
        ShortAngles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        collision_position(node, position, state);
        collision_short_rotation(node, rotation, state);
        collision_scale(node, scale, state);
        animate_collision_part(node, *part, bounds);
        ++state->track;
        ++*part;
        if (node->child) {
            walk_collision_short_rotation(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}
