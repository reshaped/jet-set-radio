#include "collision/motion.h"

typedef void (*BodyPartWalker)(CollisionModel *, BodyPart **, BoundingSphere *,
                               MotionState *);

void walk_body_rotation(CollisionModel *node, BodyPart **part,
                        BoundingSphere *bounds, MotionState *state);
void walk_body_short_rotation(CollisionModel *node, BodyPart **part,
                              BoundingSphere *bounds, MotionState *state);

/* a MOTION_QUATERNION clip walks as MOTION_ANGLES: its keys are read as
 * Angles */
BodyPartWalker body_walkers[MOTION_FORMAT_COUNT] = {
    walk_body_rotation, walk_body_rotation, walk_body_short_rotation};

int transform_body_motion(CollisionBody *body, Motion *motion, float frame)
{
    MotionState state;
    BodyPart *part;
    int format;

    body->bounds.radius = -1;
#ifdef NONMATCHING
    if (!motion || !motion->tracks ||
        !collision_frame(&frame, motion->frames)) {
        return 0;
    }
    format = motion_format(motion->index);
    if (format < 0) {
        return 0;
    }
#else
    format = motion_formats[motion->index];
#endif
    sample_motion(&state, motion, frame);
    part = body->parts;
    body_walkers[format](body->model, &part, &body->bounds, &state);
    return 1;
}

void animate_body_part(CollisionModel *node, BodyPart *part,
                       BoundingSphere *bounds)
{
    BoundingSphere *sphere_in, *sphere;
    CapsuleBounds *capsule_in, *capsule;
    Vec3 *corners;
    float matrix[4][4];
    Vec3 origin = {0, 0, 0};

    if (bounds->radius < 0) {
        njCalcPoint(0, &origin, &bounds->center);
        bounds->radius = 0;
    }
    switch (node->type) {
    case SHAPE_SPHERE:
        sphere_in = node->shape;
        sphere = part->shape;
        njCalcPoint(0, &sphere_in->center, &sphere->center);
        njGetMatrix(MATRIX_ARG(matrix));
        sphere->radius = sphere_in->radius * matrix[3][3];
        copy_bounds(sphere, &part->bounds);
        merge_spheres(bounds, sphere);
        break;
    case SHAPE_CAPSULE:
        capsule_in = node->shape;
        capsule = part->shape;
        njCalcPoint(0, &capsule_in->a, &capsule->a);
        njCalcPoint(0, &capsule_in->b, &capsule->b);
        njGetMatrix(MATRIX_ARG(matrix));
        capsule->radius = capsule_in->radius * matrix[3][3];
        bound_capsule(capsule, &part->bounds);
        merge_spheres(bounds, &part->bounds);
        break;
    case SHAPE_BOX:
        corners = part->shape;
        njCalcPoints(0, node->shape, corners, BOX_CORNERS);
        bound_corners(corners, &part->bounds);
        merge_spheres(bounds, &part->bounds);
        break;
    case SHAPE_NONE:
        break;
    default:
#ifdef NONMATCHING
        break;
#else
        for (;;) {
        }
#endif
    }
    transform_attachments(node->attachments);
    part->previous = part->position;
    njCalcPoint(0, &node->center, &part->position);
}

void walk_body_rotation(CollisionModel *node, BodyPart **part,
                        BoundingSphere *bounds, MotionState *state)
{
    while (node) {
        Vec3 *position = state->track->positions;
        Angles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        collision_position(node, position, state);
        collision_rotation(node, rotation, state);
        collision_scale(node, scale, state);
        animate_body_part(node, *part, bounds);
        ++state->track;
        ++*part;
        if (node->child) {
            walk_body_rotation(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}

void walk_body_short_rotation(CollisionModel *node, BodyPart **part,
                              BoundingSphere *bounds, MotionState *state)
{
    while (node) {
        Vec3 *position = state->track->positions;
        ShortAngles *rotation = state->track->rotations;
        Vec3 *scale = state->track->scales;
        njPushMatrixEx();
        collision_position(node, position, state);
        collision_short_rotation(node, rotation, state);
        collision_scale(node, scale, state);
        animate_body_part(node, *part, bounds);
        ++state->track;
        ++*part;
        if (node->child) {
            walk_body_short_rotation(node->child, part, bounds, state);
        }
        njPopMatrixEx();
        node = node->sibling;
    }
}
