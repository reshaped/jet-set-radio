#ifndef JGR_MOTION_MODEL_POOL_H
#define JGR_MOTION_MODEL_POOL_H

#include "ninja_memory.h"
#include "motion/mesh.h"

/* the model pool: MODEL_BUFFER_COUNT buffers of MODEL_BUFFER_SIZE bytes, each
 * holding one copied tree. a buffer's first MODEL_ALIGNMENT bytes hold its used
 * flag. the tree's joints, meshes and chunk lists fill the storage after them
 */
#define MODEL_BUFFER_SIZE 0x8000
#define MODEL_BUFFER_COUNT 64
#define MODEL_ALIGNMENT 32

typedef struct {
    unsigned used;
    char reserved[MODEL_ALIGNMENT - sizeof(unsigned)];
    char storage[MODEL_BUFFER_SIZE - MODEL_ALIGNMENT];
} ModelBuffer;

/* the pool lies over stage_buffer, whose address the original spells */
#ifdef NONMATCHING
#include "archives/buffers.h"
#define MODEL_BUFFERS ((ModelBuffer *)stage_buffer)
#else
#define MODEL_BUFFERS ((ModelBuffer *)0x8cb00000)
#endif

/* free every buffer of the pool */
void reset_model_pool(void);
/* mark a free buffer used, and return its storage. with none free the original
 * never returns, and the port returns null */
char *reserve_model_buffer(void);
/* free the buffer whose storage starts at buffer */
void release_model_buffer(void *buffer);
/* move *cursor on by the least multiple of MODEL_ALIGNMENT above bytes, so an
 * aligned size takes MODEL_ALIGNMENT more. where that reaches the buffer's end
 * the original never returns, and the port sets *cursor to null */
void advance_model_buffer(char **cursor, unsigned bytes);

/* call advance(cursor, bytes). where that nulls *cursor, the port returns 0
 * from the function that uses the macro */
#ifdef NONMATCHING
#define ADVANCE_MODEL(advance, cursor, bytes)                                  \
    do {                                                                       \
        advance(cursor, bytes);                                                \
        if (!*(cursor))                                                        \
            return 0;                                                          \
    } while (0)
#else
#define ADVANCE_MODEL(advance, cursor, bytes) advance(cursor, bytes)
#endif

/* the size of a chunk list in bytes, its CHUNK_END word included. the port
 * returns 0 for a list that doesn't end inside MODEL_BUFFER_SIZE bytes */
int vertex_bytes(int *vertices);
int polygon_bytes(short *polygons);
/* copy_model copies source's tree into a buffer of its own. it returns the
 * copy's root for free_model, or null for a null source. for a tree too big for
 * the buffer the original never returns, and the port returns null.
 * copy_model_tree copies at *cursor, and steps it */
Model *copy_model(Model *source);
Model *copy_model_tree(Model *source, char **cursor);
/* blend_models blends three trees of one shape into a buffer of its own. it
 * returns the root for free_model. c gives the joints and the polygon lists.
 * each vertex value, center and radius is a's times wa, plus b's times wb, plus
 * c's times wc. only the first vertex chunk is blended, at six floats a vertex.
 * blend_model_tree blends at *cursor, and steps it.
 *
 * every joint of c must have a mesh with vertices. blend_models returns null
 * for a null c. it returns null too where a's or b's root lacks a mesh or list
 * that c's has. where a joint below the root lacks one, the original drops it,
 * its later siblings and their subtrees. the port returns null there */
/* @bug at a joint of c without a mesh the original never returns. the port
 * returns null there */
Model *blend_models(Model *a, Model *b, Model *c, float wa, float wb, float wc);
Model *blend_model_tree(Model *a, Model *b, Model *c, float wa, float wb,
                        float wc, char **cursor);
/* free the buffer of a root from copy_model or blend_models. a null model does
 * nothing */
void free_model(Model *model);

#endif
