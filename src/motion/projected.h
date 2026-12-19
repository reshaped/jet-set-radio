#ifndef JGR_MOTION_PROJECTED_H
#define JGR_MOTION_PROJECTED_H

#include "motion/mesh.h"

/* a vertex as Ninja's Easy, Simple and full draws leave it in the vertex
 * buffer. it lies there between projecting a mesh's vertices and sending its
 * polygons. the toon draw leaves SimpleVertex's layout. x and y are screen
 * coordinates, and inverse_z is 1 / depth. the draws here change those three
 * alone */
typedef struct {
    float x, y, inverse_z;
    unsigned color;
} EasyVertex;

typedef struct {
    unsigned flags;
    float x, y, inverse_z;
    unsigned attributes[4];
} SimpleVertex;

typedef struct {
    unsigned flags;
    float x, y, inverse_z;
    unsigned attributes[12];
} FullVertex;

/* PROJECTED_VERTICES is Ninja's vertex buffer, which main gives njInit3D.
 * projected_count is the vertex count of mesh's first vertex chunk. the port
 * gives 0 where mesh has no vertices, or more than the buffer holds. the draws
 * here then draw nothing. the original counts the vertices down from it, so
 * every mesh must have one */
#ifdef NONMATCHING
#include "system/vertex_buffer.h"
_Static_assert(sizeof(FullVertex) == NINJA_SLOT_BYTES,
               "full projection stride");
extern NJS_VERTEX_BUF *_nj_vertex_buf_;
extern int _nj_vertex_num_;
#define PROJECTED_VERTICES ((void *)_nj_vertex_buf_)

static inline int projected_count(Mesh *mesh)
{
    if (mesh && mesh->vertices && _nj_vertex_buf_) {
        int count = mesh->vertices[1] >> VERTEX_COUNT_SHIFT;
        if (count > 0 && count <= _nj_vertex_num_) {
            return count;
        }
    }
    return 0;
}
#else
#include "system/display.h"
#define PROJECTED_VERTICES NINJA_VERTEX_BUFFER
#define projected_count(mesh) ((mesh)->vertices[1] >> VERTEX_COUNT_SHIFT)
#endif

/* 1 / (depth - offset), for a value of 1 / depth. the port returns value where
 * that divides by 0 */
static inline float offset_depth(float value, float offset)
{
#ifdef NONMATCHING
    float divisor = 1.0F - offset * value;
    return divisor != 0.0F ? value / divisor : value;
#else
    return value / (1 - offset * value);
#endif
}

/* what the MESH_EASY_OFFSET and MESH_SIMPLE_OFFSET draws move each projected
 * vertex by. x and y are added to its screen position, and z is taken off its
 * depth. draw_easy_mesh_offset takes the three as arguments */
extern Vec3 motion_offset;
void draw_easy_offset(Mesh *mesh);
void draw_simple_offset(Mesh *mesh);
void draw_easy_mesh_offset(Mesh *mesh, float x, float y, float z);
/* the mesh draw of each DepthMode. each divides every projected vertex's
 * inverse_z by -depth before the polygons are sent. depth must not be 0 */
void draw_easy_depth(Mesh *mesh, float depth);
void draw_simple_depth(Mesh *mesh, float depth);
void draw_full_depth(Mesh *mesh, float depth);
void draw_toon_depth(Mesh *mesh, float depth);

#endif
