#include "motion/model_pool.h"

#pragma opt_propagation off
void reset_model_pool(void)
{
#ifdef NONMATCHING
    unsigned i;
    for (i = 0; i < MODEL_BUFFER_COUNT; ++i) {
        MODEL_BUFFERS[i].used = 0;
    }
#else
    unsigned clear;
    unsigned i;
    unsigned buffer;
    unsigned stride;
    buffer = (unsigned)MODEL_BUFFERS;
    i = 0;
    stride = MODEL_BUFFER_SIZE;
    clear = 0;
    do {
        ((ModelBuffer *)buffer)->used = clear;
        buffer += stride;
        ((ModelBuffer *)buffer)->used = clear;
        buffer += stride;
        i += 2;
    } while (i < MODEL_BUFFER_COUNT);
#endif
}

#pragma opt_propagation on
Model *copy_model(Model *source)
{
    char *buffer = reserve_model_buffer();
    char *cursor = buffer;
    Model *result = copy_model_tree(source, &cursor);
#ifdef NONMATCHING
    if (!cursor) {
        result = 0;
    }
#endif
    if (!result) {
        release_model_buffer(buffer);
    } else if (result != (Model *)buffer) {
        /* copy_model_tree puts the root at buffer, so this never runs */
        for (;;) {
        }
    }
    return result;
}

Model *blend_models(Model *a, Model *b, Model *c, float wa, float wb, float wc)
{
    char *buffer = reserve_model_buffer();
    char *cursor = buffer;
    Model *result = blend_model_tree(a, b, c, wa, wb, wc, &cursor);
#ifdef NONMATCHING
    if (!cursor) {
        result = 0;
    }
#endif
    if (!result) {
        release_model_buffer(buffer);
    } else if (result != (Model *)buffer) {
        /* blend_model_tree puts the root at buffer, so this never runs */
        for (;;) {
        }
    }
    return result;
}

Model *copy_model_tree(Model *source, char **cursor)
{
    Model *result = 0;
    int bytes;
    if (source) {
        result = (Model *)*cursor;
        ADVANCE_MODEL(advance_model_buffer, cursor, sizeof(Model));
        njMemCopy(result, source, sizeof(Model));
        if (source->mesh) {
            result->mesh = (Mesh *)*cursor;
            ADVANCE_MODEL(advance_model_buffer, cursor, sizeof(Mesh));
            njMemCopy(result->mesh, source->mesh, sizeof(Mesh));
            if (source->mesh->vertices) {
                bytes = vertex_bytes(source->mesh->vertices);
                result->mesh->vertices = (int *)*cursor;
                ADVANCE_MODEL(advance_model_buffer, cursor, bytes);
                njMemCopy(result->mesh->vertices, source->mesh->vertices,
                          bytes);
            }
            if (source->mesh->polygons) {
                bytes = polygon_bytes(source->mesh->polygons);
                result->mesh->polygons = *cursor;
                ADVANCE_MODEL(advance_model_buffer, cursor, bytes);
                njMemCopy(result->mesh->polygons, source->mesh->polygons,
                          bytes);
            }
        }
        result->child = copy_model_tree(source->child, cursor);
        result->sibling = copy_model_tree(source->sibling, cursor);
    }
    return result;
}
