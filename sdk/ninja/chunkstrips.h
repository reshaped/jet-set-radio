#ifndef JGR_CHUNKSTRIPS_H
#define JGR_CHUNKSTRIPS_H

#include <ninja.h>
#ifdef DREAMCAST
#include <sh4zam/shz_cdefs.h>
#endif

/* a vertex as transform_chunk_vertices and transform_lit_chunk_vertices write
 * it, 32 bytes through a store queue. x, y and z are its view coordinates. sx
 * and sy are its screen coordinates, and ooz is 1 / z. the lit transform sets
 * intensity from the vertex's normal, as struct ChunkLight says. the other
 * transform sets it to 1 */
typedef struct {
    Int lit; /* 1 where intensity is above 0, else 0. it indexes chunk_colors */
    Float sx, sy, ooz;
    Float intensity;
    Float x, y, z;
} ChunkVertex;

/* what the two transforms take, in the order their assembly reads it. x, y and
 * z are the light's direction in view space. the lit transform turns a
 * vertex's normal by the current matrix. the vertex's intensity is ambient,
 * plus intensity times the dot product of the turned normal and the direction.
 * the other transform reads none of x, y, z, intensity and ambient.
 *
 * count vertices are read from data and written to destination. queue is
 * destination's address in the store queue area. sx is x times scale_x over z,
 * plus cx. sy is y times scale_y over z, plus cy */
struct ChunkLight {
    Float x, y, z, intensity, ambient;
    Int count;
    Sint16 *data;
    ChunkVertex *destination;
    void *queue;
    Float scale_x, scale_y, cx, cy;
};

/* set_chunk_light_direction sets the direction, and takes scale_x, scale_y, cx
 * and cy from the screen at the call. set_chunk_light_intensity sets ambient,
 * and intensity to its argument negated. draw_chunk_vlist sets count, data,
 * destination and queue for each vertex chunk */
extern struct ChunkLight chunk_light;
/* the packed color of a dark vertex, then of a lit one */
extern Uint32 chunk_colors[2];

/* draw count strips of list, and return the address after the last vertex
 * written. sq is the first vertex's address, as an njStartVertex function
 * returns it. a strip is its length, then an index into vertices for each of
 * its vertices. a texture draw reads a u and a v after each index, and
 * multiplies both by scale.
 *
 * count must be at least 1, and each length at least 3 or at most -3. each
 * loop, over the strips and over a strip's triangles, runs once before it
 * tests its count.
 *
 * count is the strip count and nothing else. Ninja's own strip draws skip
 * Sint16s after each index from a strip's third. bits 14 and 15 of their count
 * say how many. these draws have no such bits.
 *
 * a triangle that faces away is culled, by its winding on the screen. a
 * negative length reverses the test for its strip. a clipped draw also skips
 * a triangle with a vertex whose z is not above 1.
 *
 * a lit draw colors each vertex by chunk_colors[lit]. it splits a triangle
 * that has both lit and dark vertices where intensity crosses 0. the other
 * draws color every vertex by chunk_colors[1] */
Uint32 *draw_chunk_texture(Sint16 *list, ChunkVertex *vertices, Int count,
                           Uint32 *sq, Float scale);
Uint32 *draw_lit_chunk_texture(Sint16 *list, ChunkVertex *vertices, Int count,
                               Uint32 *sq, Float scale);
Uint32 *draw_chunk_texture_clipped(Sint16 *list, ChunkVertex *vertices,
                                   Int count, Uint32 *sq, Float scale);
Uint32 *draw_lit_chunk_texture_clipped(Sint16 *list, ChunkVertex *vertices,
                                       Int count, Uint32 *sq, Float scale);
Uint32 *draw_chunk_polygon(Sint16 *list, ChunkVertex *vertices, Int count,
                           Uint32 *sq);
Uint32 *draw_lit_chunk_polygon(Sint16 *list, ChunkVertex *vertices, Int count,
                               Uint32 *sq);
Uint32 *draw_chunk_polygon_clipped(Sint16 *list, ChunkVertex *vertices,
                                   Int count, Uint32 *sq);
Uint32 *draw_lit_chunk_polygon_clipped(Sint16 *list, ChunkVertex *vertices,
                                       Int count, Uint32 *sq);

#endif
