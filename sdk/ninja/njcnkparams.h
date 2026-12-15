#ifndef NJCNKPARAMS_H
#define NJCNKPARAMS_H

#include <sg_xpt.h>
#include <njtypes.h>

/* the arguments of the easy and simple vertex routines, in _nj_vertex_easy and
 * _nj_vertex_simple. light, scale and ambient are a directional light: its
 * direction, its intensity negated, and the ambient level. a routine that
 * doesn't light skips those 5 words. queue is the store queue address that
 * writes destination, the vertex buffer */
typedef struct {
    NJS_VECTOR light;
    Float scale, ambient;
    Int count;
    void *source;
    void *destination;
    void *queue;
    Float scale_x, scale_y, cx, cy;
} CnkVertexParams;

#ifdef NONMATCHING
/* a multilight buffer as one struct, for the port. the original defines the
 * same parts in njGlobal.c as separate variables, in this order.
 * njInitGlobal sets its first 48 words, from source through the first half of
 * destination. the buffer takes 288 bytes, nine 32-byte cache lines */
typedef struct {
    NJS_MATRIX source;
    Sint32 count;
    Float reserved[3];
    Float matrix_destination[4];
    Float destination[48];
} CnkLightBuffer;

_Static_assert(sizeof(CnkLightBuffer) == 288, "Ninja lighting buffer size");
extern CnkLightBuffer _nj_cnk_easy_multilight_buffer_;
extern CnkLightBuffer _nj_cnk_simple_multilight_buffer_;
#endif

#endif
