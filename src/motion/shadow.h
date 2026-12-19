#ifndef JGR_SHADOW_H
#define JGR_SHADOW_H

#include "motion/mesh.h"

/* The shadow draws borrow save_buffer for one volume at a time. */
#define SHADOW_VERTICES ((int *)0x8cfc0000)
#if defined(DREAMCAST) && SHINE_SCENERY
/* shadow_faces reads points while writing both lists. At 32 KiB intervals
 * all three evict one another from the same SH-4 cache lines. The two
 * rings of 32 points fit in the first KiB. Keep 32 KiB for each list. */
#define SHADOW_BACK_FACES ((short *)0x8cfc0800)
#define SHADOW_POLYGONS ((short *)0x8cfc9000)
#else
#define SHADOW_POLYGONS ((short *)0x8cfc8000)
#define SHADOW_BACK_FACES ((short *)0x8cfd0000)
#endif

/* how many points shadow_faces can index. front_edges has a word for each
 * point, and each word a bit for each point */
enum { SHADOW_POINT_LIMIT = 32 };

/* what shadow_faces works on. points is count vertices, then their count far
 * ends. indices gets the volume's triangles, three point indices each, then a 0
 * word and a CHUNK_END word. back_faces gets three indices for each face turned
 * from the light. front_edges has a word for each point. bit b of word a says a
 * face turned to the light joins points a and b. light is the direction the
 * light travels */
typedef struct {
    Vec3 *points;
    int count;
    short *indices;
    short *back_faces;
    unsigned *front_edges;
    Vec3 *light;
} ShadowWork;

/* shadow_projection_scale's default: PLAY_SHADOW_XZ on x and z, and
 * PLAY_SHADOW_Y on y. the scripted camera's update_camera sets
 * EVENT_SHADOW_SCALE times those, and destroy_camera sets them back.
 * SHADOW_EXTRUSION is the light length that the camera code gives
 * set_light_vector */
#define PLAY_SHADOW_XZ 30
#define PLAY_SHADOW_Y 10
#define EVENT_SHADOW_SCALE 10
#define SHADOW_EXTRUSION 500

/* draw_rotated_mesh moves one vertex of its mesh by light_vector times this,
 * axis by axis */
extern Vec3 shadow_projection_scale;
void set_shadow_projection_scale(float x, float y, float z);
/* the unit direction the light travels, and how far draw_extruded_shadow
 * extrudes along it. light_vector is in the space the current matrix maps into.
 * both shadow draws add it to vertices taken through that matrix */
extern Vec3 light_vector;
extern float light_length;
/* the angle about y that draw_rotated_mesh turns its mesh by */
extern int mesh_rotation;
void set_light_vector(Vec3 *vector, float length);
void set_mesh_rotation(int angle);
/* draw_rotated_mesh is MESH_ROTATED's draw. it draws mesh as a modifier volume,
 * turned by mesh_rotation about y. it builds the turned vertices in
 * SHADOW_VERTICES. the first vertex whose x is +0.0 goes to the current
 * matrix's origin. light_vector, scaled axis by axis by
 * shadow_projection_scale, is added to it. mesh->vertices is one chunk of
 * positions. draw_rotated_object draws model's tree that way, in its bind pose
 */
void draw_rotated_mesh(Mesh *mesh);
void draw_rotated_object(Model *model);

/* points holds count vertices, with room for count more after them, and count
 * must be at least 1. extrude_vertices fills that room with each vertex's far
 * end: the vertex moved by light times length. clip_extrusion then takes each
 * vertex and its far end as an edge. it moves an end at a z under 1 along its
 * edge to z = 1. it returns 0, or -1 at the first edge with both ends under 1.
 * it leaves the edges before that one clipped */
/* @bug where clip_extrusion moves an edge's vertex, it then tests the edge's x
 * difference as the far end's depth. where that is under 1, it moves the far
 * end too. it takes that difference and the vertex's new y as the two ends'
 * depths */
void extrude_vertices(Vec3 *points, int count, Vec3 *light, float length);
int clip_extrusion(Vec3 *points, int count);
/* clear a front_edges table. nothing calls it, and shadow_faces clears its
 * own */
void clear_shadow_edges(unsigned front_edges[SHADOW_POINT_LIMIT]);
/* write the triangles of a shadow volume to work->indices, and return how many.
 * strips counts the triangle strips at indices, and must be at least 1. they
 * lie as a CHUNK_VOLUME_STRIPS chunk holds them. each is a length, negative for
 * the other winding, then that many point indices. each strip must have three
 * points or more. every index must be under SHADOW_POINT_LIMIT and work->count.
 * each triangle turned to the light is written as it is. its far ends are
 * written too, with the other winding. each edge it shares with a triangle
 * turned away gives the two triangles of the side between them */
int shadow_faces(short *indices, int strips, ShadowWork *work);
/* MESH_SHADOW's draw. it extrudes mesh's vertices light_length along
 * light_vector, and draws what lies between as a modifier volume.
 * mesh->vertices is one chunk of positions. it draws nothing where the first
 * word of mesh->polygons isn't CHUNK_VOLUME_STRIPS, or where clip_extrusion
 * returns -1. it builds the volume in SHADOW_VERTICES and SHADOW_POLYGONS.
 * count vertices take 12 + 24 * count bytes there, and faces triangles 10 + 6 *
 * faces */
void draw_extruded_shadow(Mesh *mesh);

#endif
