#include "collision/model.h"

void transform_collision_model(CollisionModel *node, CollisionPart *parts,
                               Bounds *box)
{
    CollisionPart *part = parts;
    Vec3 origin = {0, 0, 0};
    transform_point(&origin, &box->min);
    box->max = box->min;
    transform_collision_parts(node, &part, box);
}

void transform_collision_parts(CollisionModel *node, CollisionPart **part,
                               Bounds *box)
{
    MovingGeometry *geometry;
    Geometry *source;
    while (node) {
        njPushMatrixEx();
        njTranslateEx(&node->position);
        njRotateEx(&node->rotation, 0);
        njScaleEx(&node->scale);
        switch (node->type) {
        case COLLISION_MESH:
            geometry = (*part)->geometry;
            source = node->shape;
            if (geometry->current_vertex_buffer) {
                transform_points(source->vertices, geometry->vertices[0],
                                 geometry->vertex_count);
                geometry->current_vertex_buffer = 0;
            } else {
                transform_points(source->vertices, geometry->vertices[1],
                                 geometry->vertex_count);
                geometry->current_vertex_buffer = 1;
            }
            bound_moving_geometry(box, geometry);
            break;
        case COLLISION_TRANSFORM:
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
        ++*part;
        transform_collision_parts(node->child, part, box);
        njPopMatrixEx();
        node = node->sibling;
    }
}
