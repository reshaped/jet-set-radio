#include "collision/model.h"

/* the size of n parts, faces and vertices: 24, 36 and 12 bytes each on the
 * SH-4. VERTEX_BYTES, and under CodeWarrior PART_BYTES and FACE_BYTES, spell
 * each product with a shift and an add */
#ifdef __MWERKS__
#define PART_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 8)
#define FACE_BYTES(n) ((((n) << 3) + (unsigned)(n)) * 4)
#else
#define PART_BYTES(n) ((n) * sizeof(CollisionPart))
#define FACE_BYTES(n) ((n) * sizeof(Face))
#endif
#define VERTEX_BYTES(n) ((((n) << 1) + (unsigned)(n)) * 4)

CollisionGroup *create_collision_group(CollisionModel *model)
{
    CollisionPart *part;
    unsigned count = 0;
    unsigned size = 0;
    char *data;
    CollisionGroup *group;

    size += sizeof(CollisionGroup);
    count_collision_parts(model, &count);
#ifdef NONMATCHING
    if (!model || count > (~0U - size) / sizeof(CollisionPart)) {
        return 0;
    }
#endif
    size += PART_BYTES(count);
    size_collision_parts(model, &size);
#ifdef NONMATCHING
    if (!size) {
        return 0;
    }
#endif
#if defined(DREAMCAST) && defined(NONMATCHING)
    data = allocate_collision_bytes(size, COLLISION_KIND_group_model);
#else
    data = syMalloc(size);
#ifdef NONMATCHING
    if (!data) {
        return 0;
    }
#endif
#endif
    group = (CollisionGroup *)data;
    data += sizeof(CollisionGroup);
    group->mask = model->mask;
    group->model = model;
    group->parts = (CollisionPart *)data;
    data += PART_BYTES(count);
    group->count = count;
    part = group->parts;
    init_collision_parts(model, &part, &data);
    attachment_positions = 0;
    /* each call poses into the buffer the last one didn't, so both buffers
     * start in the bind pose */
    transform_collision_model(group->model, group->parts, &group->bounds);
    transform_collision_model(group->model, group->parts, &group->bounds);
    return group;
}

void init_collision_parts(CollisionModel *node, CollisionPart **part,
                          char **data)
{
    unsigned short i;
    MovingGeometry *geometry;
    Geometry *source;

    while (node) {
        switch (node->type) {
        case COLLISION_MESH:
            geometry = (MovingGeometry *)*data;
            *data += sizeof(MovingGeometry);
            source = node->shape;
            geometry->vertices[0] = (Vec3 *)*data;
            *data += VERTEX_BYTES(source->vertex_count);
            geometry->vertices[1] = (Vec3 *)*data;
            *data += VERTEX_BYTES(source->vertex_count);
            geometry->faces = (Face *)*data;
            *data += FACE_BYTES(source->face_count);
            geometry->vertex_count = source->vertex_count;
            geometry->face_count = source->face_count;
            geometry->current_vertex_buffer = 0;
            for (i = 0; i < source->face_count; ++i) {
                geometry->faces[i] = source->faces[i];
            }
            (*part)->geometry = geometry;
            break;
        case COLLISION_TRANSFORM:
            (*part)->geometry = 0;
            break;
        default:
#ifdef NONMATCHING
            return;
#else
            for (;;) {
            }
#endif
        }
        (*part)->type = node->type;
        (*part)->mask = node->mask;
        ++*part;
        init_collision_parts(node->child, part, data);
        node = node->sibling;
    }
}

#ifdef NONMATCHING
static int valid_geometry(const Geometry *mesh)
{
    unsigned i, j;
    if (!mesh || (mesh->vertex_count && !mesh->vertices) ||
        (mesh->face_count && !mesh->faces)) {
        return 0;
    }
    for (i = 0; i < mesh->face_count; ++i) {
        const Face *face = &mesh->faces[i];
        unsigned count = (face->flags & STRIP_TRIANGLE_COUNT) + 2;
        if (!face->indices) {
            return 0;
        }
        for (j = 0; j < count; ++j) {
            if ((unsigned)face->indices[j] >= mesh->vertex_count) {
                return 0;
            }
        }
    }
    return 1;
}
#endif

void size_collision_parts(CollisionModel *node, unsigned *size)
{
    Geometry *source;
    while (node) {
#ifdef NONMATCHING
        unsigned previous = *size;
#endif
        switch (node->type) {
        case COLLISION_MESH:
            *size += sizeof(MovingGeometry);
            source = node->shape;
#ifdef NONMATCHING
            if (!valid_geometry(source)) {
                *size = 0;
                return;
            }
#endif
            *size += VERTEX_BYTES(source->vertex_count);
            *size += VERTEX_BYTES(source->vertex_count);
            *size += FACE_BYTES(source->face_count);
            break;
        case COLLISION_TRANSFORM:
            break;
        default:
#ifdef NONMATCHING
            *size = 0;
            return;
#else
            for (;;) {
            }
#endif
        }
#ifdef NONMATCHING
        if (*size < previous) {
            *size = 0;
            return;
        }
#endif
        size_collision_parts(node->child, size);
#ifdef NONMATCHING
        if (!*size) {
            return;
        }
#endif
        node = node->sibling;
    }
}
