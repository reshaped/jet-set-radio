#ifndef JGR_MESH_H
#define JGR_MESH_H

#include "motion/motion.h"

/* Ninja's chunk lists: a vertex list of 32-bit words and a polygon list of
 * 16-bit words. a CHUNK_END word ends each. the low byte of a chunk's first
 * word is its type. a vertex chunk opens with VERTEX_HEADER_WORDS words. the
 * high half of the first is the chunk's length in words after it. the high half
 * of the second is the chunk's vertex count. a volume chunk opens with
 * VOLUME_HEADER_SHORTS shorts. they are its type, its length in shorts after
 * that one, and its count of strips or triangles */
#define CHUNK_TYPE_MASK 0xff
#define CHUNK_TEXTURE 8
#define CHUNK_VERTEX_XYZ 34
#define CHUNK_VOLUME_TRIANGLES 56
#define CHUNK_VOLUME_STRIPS 58
#define CHUNK_END 0xff
#define VERTEX_HEADER_WORDS 2
#define VERTEX_LENGTH_SHIFT 16
#define VERTEX_COUNT_SHIFT 16
enum {
    VOLUME_CHUNK_TYPE,
    VOLUME_CHUNK_LENGTH,
    VOLUME_CHUNK_COUNT,
    VOLUME_HEADER_SHORTS
};

/* center and radius bound the mesh, in its joint's space */
struct Mesh {
    int *vertices;
    void *polygons;
    Vec3 center;
    float radius;
};

/* the view cone of the sphere tests. setup_view_cone sets view_tangent and
 * view_secant from 1.2 times half the camera's angle, view.c's VIEW_CONE_SCALE.
 * view_distance is the depth limit of draw_visible_easy and
 * draw_visible_simple. nothing sets it, so it stays 0 */
extern float view_distance, view_tangent, view_secant;
void setup_view_cone(Camera *camera);
/* each takes a sphere's center through the current matrix. each returns 0 for a
 * center deeper than distance, or a sphere wholly behind the eye. each returns
 * 0 too where its cone test fails, and otherwise 1. sphere_visible's cone test
 * passes every sphere that reaches into the cone. sphere_depth_visible sets
 * *depth to the center's depth either way */
/* @bug sphere_depth_visible's cone test fails some spheres that reach into the
 * cone, as view.c says */
int sphere_visible(Vec3 *center, float radius, float distance);
int sphere_depth_visible(Vec3 *center, float radius, float distance,
                         float *depth);
/* sphere_visible, for a sphere at the current matrix's origin */
int origin_visible(float radius, float distance);
/* Ninja's chunk draws, through the current matrix. the caller must bracket
 * these two with njGetkmPointer and njSetkmPointer. each returns -1 for a mesh
 * that njCnkModelClip rejects under NJD_CONTROL_3D_MODEL_CLIP, and otherwise 0
 */
int _njCnkEasyDrawModel(Mesh *mesh);
int _njCnkSimpleDrawModel(Mesh *mesh);
/* these call njGetkmPointer and njSetkmPointer themselves. njCnkEasyDrawModel,
 * njCnkSimpleDrawModel and njCnkDrawModel project the vertices into Ninja's
 * vertex buffer, then send the polygons. a draw with null polygons stops after
 * the projection. a draw with null vertices sends the polygons from the
 * vertices already in the buffer */
void njCnkEasyDrawModel(Mesh *mesh);
void njCnkSimpleDrawModel(Mesh *mesh);
void njCnkDrawModel(Mesh *mesh);
void njCnkModDrawModel(Mesh *mesh);
/* each draws mesh where sphere_visible passes its bounding sphere at
 * view_distance. a null mesh draws nothing */
void draw_visible_easy(Mesh *mesh);
void draw_visible_simple(Mesh *mesh);

/* draw mesh as a toon mesh, between its own njGetkmPointer and
 * njSetkmPointer */
void draw_toon_model(Mesh *mesh);

#ifdef NONMATCHING
/* the port draws all of a motion's toon meshes between one njGetkmPointer and
 * njSetkmPointer. draw_toon_object draws a tree the same way, and
 * draw_toon_joint draws one mesh without the pair. the original makes the pair
 * of calls around every mesh, in draw_toon_model */
void njGetkmPointer(void);
void njSetkmPointer(void);
void draw_toon_joint(void *mesh);

static inline void begin_joint_draw(int mode)
{
    if (mode == MESH_TOON) {
        njGetkmPointer();
    }
}

static inline void draw_joint_mesh(int mode, Mesh *mesh)
{
    if (mode == MESH_TOON) {
        draw_toon_joint(mesh);
    } else {
        mesh_renderers[mode](mesh);
    }
}

static inline void end_joint_draw(int mode)
{
    if (mode == MESH_TOON) {
        njSetkmPointer();
    }
}
#else
#define begin_joint_draw(mode) ((void)0)
#define draw_joint_mesh(mode, mesh) mesh_renderers[mode](mesh)
#define end_joint_draw(mode) ((void)0)
#endif

#endif
