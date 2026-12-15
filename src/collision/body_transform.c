#include "collision/body_model.h"

void transform_body(CollisionModel *node, BodyPart *parts,
                    BoundingSphere *bounds)
{
    BodyPart *part = parts;
    Vec3 origin = {0, 0, 0};
    transform_point(&origin, &bounds->center);
    bounds->radius = 0;
    transform_body_parts(node, &part, bounds);
}

void transform_body_parts(CollisionModel *node, BodyPart **part,
                          BoundingSphere *bounds)
{
    BoundingSphere *sphere_in, *sphere;
    CapsuleBounds *capsule_in, *capsule;
    Vec3 *corners;

    while (node) {
        njPushMatrixEx();
        njTranslateEx(&node->position);
        njRotateEx(&node->rotation, 0);
        njScaleEx(&node->scale);
        switch (node->type) {
        case SHAPE_SPHERE:
            sphere_in = node->shape;
            sphere = (*part)->shape;
            transform_point(&sphere_in->center, &sphere->center);
            sphere->radius = sphere_in->radius;
            copy_bounds(sphere, &(*part)->bounds);
            merge_spheres(bounds, &(*part)->bounds);
            break;
        case SHAPE_CAPSULE:
            capsule_in = node->shape;
            capsule = (*part)->shape;
            transform_point(&capsule_in->a, &capsule->a);
            transform_point(&capsule_in->b, &capsule->b);
            capsule->radius = capsule_in->radius;
            bound_capsule(capsule, &(*part)->bounds);
            merge_spheres(bounds, &(*part)->bounds);
            break;
        case SHAPE_BOX:
            corners = (*part)->shape;
            transform_points(node->shape, corners, BOX_CORNERS);
            bound_corners(corners, &(*part)->bounds);
            merge_spheres(bounds, &(*part)->bounds);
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
        (*part)->previous = (*part)->position;
        transform_point(&node->center, &(*part)->position);
        ++*part;
        transform_body_parts(node->child, part, bounds);
        njPopMatrixEx();
        node = node->sibling;
    }
}
