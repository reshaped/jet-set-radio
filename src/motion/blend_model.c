#include "motion/model_pool.h"

typedef void (*AdvanceBuffer)(char **, unsigned);

/* a vertex chunk's two header words each hold a count above CHUNK_COUNT_SHIFT.
 * the first counts the words after it, and the second the vertices. a vertex is
 * VERTEX_FLOATS floats, a position and a normal */
#define CHUNK_COUNT_SHIFT 16
#define VERTEX_FLOATS 6

/* CodeWarrior's arm loads advance_model_buffer's address and copies cursor to
 * R4 in asm, where blend_model_tree calls vertex_allocator */
#ifdef __MWERKS__
static inline AdvanceBuffer vertex_allocator(register char **cursor)
{
    register AdvanceBuffer advance;
    /* clang-format off */
    asm {
        MOV.L advance_model_buffer, R0
        MOV R0, advance
        MOV cursor, R4
    }
    /* clang-format on */
    return advance;
}
#else
#define vertex_allocator(cursor) advance_model_buffer
#endif

#ifdef NONMATCHING
static int has_vertex_data(const Mesh *mesh, unsigned count,
                           unsigned chunk_type)
{
    unsigned header = (unsigned)mesh->vertices[0];
    unsigned words = header >> CHUNK_COUNT_SHIFT;
    if (header == CHUNK_END || (header & CHUNK_TYPE_MASK) != chunk_type) {
        return 0;
    }
    return words >= 1 && (words - 1) / VERTEX_FLOATS >= count &&
           ((unsigned)mesh->vertices[1] >> CHUNK_COUNT_SHIFT) >= count;
}
#endif

#define WEIGHTED(field)                                                        \
    (a->mesh->field * wa + b->mesh->field * wb + c->mesh->field * wc)

/* each node copies c's node, its polygon list and the two header words of its
 * first vertex chunk. that chunk's vertices follow, then CHUNK_END. the
 * vertices and the bounding sphere are a's, b's and c's weighted by wa, wb and
 * wc. a's and b's lists must hold as many vertices. a node is 0 in the copy
 * where a or b lacks a part c has. it is 0 too where c's mesh has no vertex
 * list. the original keeps the rest of the tree around such a node. the port
 * returns 0 for the whole tree */
Model *blend_model_tree(Model *a, Model *b, Model *c, float wa, float wb,
                        float wc, char **cursor)
{
    Model *result;

    if (c) {
        if (!a || !b || !c) {
            return 0;
        }
        result = (Model *)*cursor;
        ADVANCE_MODEL(advance_model_buffer, cursor, sizeof(Model));
        njMemCopy(result, c, sizeof(Model));
        if (c->mesh) {
            if (!a->mesh || !b->mesh || !c->mesh) {
                return 0;
            }
            result->mesh = (Mesh *)*cursor;
            ADVANCE_MODEL(advance_model_buffer, cursor, sizeof(Mesh));
            if (c->mesh->vertices) {
                int bytes;
                unsigned i, n, count;
                int *out, *va, *vb, *vc;
                float value, x, y, z;
                Mesh *target;
                AdvanceBuffer advance;

                if (!a->mesh->vertices || !b->mesh->vertices ||
                    !c->mesh->vertices) {
                    return 0;
                }
#ifdef NONMATCHING
                if (*c->mesh->vertices == CHUNK_END) {
                    return 0;
                }
                n = (unsigned)c->mesh->vertices[1] >> CHUNK_COUNT_SHIFT;
                {
                    unsigned chunk_type =
                        (unsigned)c->mesh->vertices[0] & CHUNK_TYPE_MASK;
                    if (!has_vertex_data(a->mesh, n, chunk_type) ||
                        !has_vertex_data(b->mesh, n, chunk_type) ||
                        !has_vertex_data(c->mesh, n, chunk_type)) {
                        return 0;
                    }
                }
#endif
                bytes = vertex_bytes(c->mesh->vertices);
                advance = vertex_allocator(cursor);
#ifndef NONMATCHING
                n = c->mesh->vertices[1] >> CHUNK_COUNT_SHIFT;
#endif
                va = a->mesh->vertices + VERTEX_HEADER_WORDS;
                vb = b->mesh->vertices + VERTEX_HEADER_WORDS;
                vc = c->mesh->vertices + VERTEX_HEADER_WORDS;

                /* count is n * VERTEX_FLOATS, as shifts and an add */
                count = n << 1;
                count += n;
                target = result->mesh;
                count <<= 1;

                /* noreorder keeps the read of *cursor and the call below
                 * after count's arithmetic */
#ifdef __MWERKS__
                /* clang-format off */
                asm { .set noreorder }
/* clang-format on */
#endif
                target->vertices = (int *)*cursor;
                ADVANCE_MODEL(advance, cursor, bytes);
#ifdef __MWERKS__
                /* clang-format off */
                asm { .set reorder }
/* clang-format on */
#endif
                njMemCopy(result->mesh->vertices, c->mesh->vertices,
                          VERTEX_HEADER_WORDS * sizeof(int));
                out = result->mesh->vertices + VERTEX_HEADER_WORDS;
                i = 0;
                if (i < count) {
                    do {
                        njMemCopy(&x, va, 4);
                        njMemCopy(&y, vb, 4);
                        njMemCopy(&z, vc, 4);
                        value = x * wa + y * wb + z * wc;
                        njMemCopy(out, &value, 4);
                        ++out;
                        ++va;
                        ++vb;
                        ++vc;
                    } while (++i < count);
                }
                *out = CHUNK_END;
            } else {
                result->mesh->vertices = 0;
                return 0;
            }
            /* the volatile cast reads c->mesh again after the vertex
             * stores */
            if (((volatile Model *)c)->mesh->polygons) {
                int bytes = polygon_bytes(c->mesh->polygons);
                if (!a->mesh->polygons || !b->mesh->polygons ||
                    !c->mesh->polygons) {
                    return 0;
                }
                result->mesh->polygons = *cursor;
                ADVANCE_MODEL(advance_model_buffer, cursor, bytes);
                njMemCopy(result->mesh->polygons, c->mesh->polygons, bytes);
            } else {
                result->mesh->polygons = 0;
            }
            result->mesh->center.x = WEIGHTED(center.x);
            result->mesh->center.y = WEIGHTED(center.y);
            result->mesh->center.z = WEIGHTED(center.z);
            result->mesh->radius = WEIGHTED(radius);
            result->child = blend_model_tree(a->child, b->child, c->child, wa,
                                             wb, wc, cursor);
#ifdef NONMATCHING
            if (c->child && !result->child) {
                return 0;
            }
#endif
            result->sibling = blend_model_tree(a->sibling, b->sibling,
                                               c->sibling, wa, wb, wc, cursor);
#ifdef NONMATCHING
            if (c->sibling && !result->sibling) {
                return 0;
            }
#endif
        } else {
#ifdef NONMATCHING
            return 0;
#else
            /* @bug a node of c without a mesh loops forever here */
            for (;;) {
            }
#endif
        }
    } else {
        if (a || b || c) {
            return 0;
        }
        return 0;
    }
    return result;
}
