#include "stages/stage_targets.h"
#include "motion/mesh.h"
#include "ninja_memory.h"

static inline unsigned target_vertex_bytes(int *vertices)
{
    unsigned stride;
    switch (vertices[0] & TARGET_VERTEX_TYPE_MASK) {
    case TARGET_XYZ_COLOR:
        stride = TARGET_XYZ_WORDS;
        break;
    case TARGET_XYZ_NORMAL_COLOR:
        stride = TARGET_XYZ_NORMAL_WORDS;
        break;
    default:
#ifdef NONMATCHING
        return 0;
#else
        for (;;) {
        }
#endif
    }
#ifdef NONMATCHING
    return ((unsigned)vertices[1] >> TARGET_COUNT_SHIFT) *
               (stride * sizeof(int)) +
           TARGET_LIST_EXTRA_BYTES;
#else
    return (vertices[1] >> TARGET_COUNT_SHIFT) * (stride * sizeof(int)) +
           TARGET_LIST_EXTRA_BYTES;
#endif
}

/* the port rounds each vertex list up to a pointer's alignment, which the
 * Model after it needs */
static inline unsigned vertex_storage(unsigned bytes)
{
    return (bytes + sizeof(void *) - 1) & ~(sizeof(void *) - 1);
}

Model *copy_target_model(Model *source, char **cursor)
{
    Model *copy;
    Mesh *mesh;

    if (source) {
        copy = (Model *)*cursor;
        *cursor += sizeof(Model);
        njMemCopy(copy, source, sizeof(Model));
        if (source->mesh) {
            mesh = (Mesh *)*cursor;
            *cursor += sizeof(Mesh);
            njMemCopy(mesh, source->mesh, sizeof(Mesh));
            if (source->mesh->vertices) {
                int *vertices = source->mesh->vertices;
                unsigned size = target_vertex_bytes(vertices);
                mesh->vertices = (int *)*cursor;
#ifdef NONMATCHING
                *cursor += vertex_storage(size);
#else
                *cursor += size;
#endif
                njMemCopy(mesh->vertices, vertices, size);
            }
            copy->mesh = mesh;
        }
        copy->child = copy_target_model(copy->child, cursor);
        copy->sibling = copy_target_model(copy->sibling, cursor);
        return copy;
    }
    return 0;
}

void size_target_model(Model *source, unsigned *size)
{
    while (source) {
#ifdef NONMATCHING
        unsigned bytes = sizeof(Model);
        if (source->mesh) {
            bytes += sizeof(Mesh);
            if (source->mesh->vertices) {
                unsigned vertices = target_vertex_bytes(source->mesh->vertices);
                if (!vertices) {
                    *size = 0;
                    return;
                }
                bytes += vertex_storage(vertices);
            }
        }
        if (bytes > ~0U - *size) {
            *size = 0;
            return;
        }
        *size += bytes;
#else
        *size += sizeof(Model);
        if (source->mesh) {
            *size += sizeof(Mesh);
            if (source->mesh->vertices) {
                *size += target_vertex_bytes(source->mesh->vertices);
            }
        }
#endif
        size_target_model(source->child, size);
#ifdef NONMATCHING
        if (!*size) {
            return;
        }
#endif
        source = source->sibling;
    }
}
