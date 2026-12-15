#pragma opt_propagation off
#include "motion/shadow.h"
#include "draw/matrix.h"

#pragma opt_common_subs off
void draw_extruded_shadow(Mesh *mesh)
{
    unsigned front_edges[SHADOW_POINT_LIMIT];
    Mesh shadow;
    ShadowWork work;
    int count;
    int *end;
    Vec3 *points;
    short *polygons;
    int strips;
    int faces;

    shadow = *mesh;
    shadow.vertices = SHADOW_VERTICES;
    shadow.polygons = SHADOW_POLYGONS;
    count = mesh->vertices[1] >> VERTEX_COUNT_SHIFT;
    polygons = mesh->polygons;
#ifdef NONMATCHING
    if (!polygons || polygons[VOLUME_CHUNK_TYPE] != CHUNK_VOLUME_STRIPS) {
        return;
    }
    strips = polygons[VOLUME_CHUNK_COUNT];
#else
    strips = polygons[VOLUME_CHUNK_COUNT];
    if (polygons[VOLUME_CHUNK_TYPE] != CHUNK_VOLUME_STRIPS) {
        return;
    }
#endif

    points = (Vec3 *)(SHADOW_VERTICES + VERTEX_HEADER_WORDS);
    njCalcPoints(0, (Vec3 *)(mesh->vertices + VERTEX_HEADER_WORDS), points,
                 count);
    extrude_vertices(points, count, &light_vector, light_length);
    end = (int *)MOTION_KEY(Vec3, points, count, 2 * sizeof(float));
    *end = CHUNK_END;
    if (clip_extrusion((Vec3 *)(SHADOW_VERTICES + VERTEX_HEADER_WORDS),
                       count)) {
        return;
    }

    /* the vertex chunk holds the count vertices and their far ends. its length
     * counts three words for each of those, and one for the second header word
     */
    SHADOW_VERTICES[0] =
        (((((count << 1) + (unsigned)count) << 1) + 1) << VERTEX_LENGTH_SHIFT) |
        CHUNK_VERTEX_XYZ;
    SHADOW_VERTICES[1] = (count * 2) << VERTEX_COUNT_SHIFT;
    SHADOW_POLYGONS[VOLUME_CHUNK_TYPE] = CHUNK_VOLUME_TRIANGLES;
    work.points = (Vec3 *)(SHADOW_VERTICES + VERTEX_HEADER_WORDS);
    work.count = count;
    work.indices = SHADOW_POLYGONS + VOLUME_HEADER_SHORTS;
    work.back_faces = SHADOW_BACK_FACES;
    work.front_edges = front_edges;
    work.light = &light_vector;
    faces = shadow_faces(polygons + VOLUME_HEADER_SHORTS, strips, &work);

    /* @bug the bounding sphere grows by half the extrusion toward the far
     * ends, but its center is still in mesh's space: unlike the vertices, it
     * never went through the current matrix, and the draw below takes both as
     * they are */
    shadow.center.x += light_vector.x * light_length * 0.5F;
    shadow.center.y += light_vector.y * light_length * 0.5F;
    shadow.center.z += light_vector.z * light_length * 0.5F;
    shadow.radius += light_length * 0.5F;
    /* the chunk's length counts the face count, three indices a face, and the 0
     * shadow_faces leaves after them */
    SHADOW_POLYGONS[VOLUME_CHUNK_LENGTH] = (faces << 1) + (unsigned)faces + 2;
    SHADOW_POLYGONS[VOLUME_CHUNK_COUNT] = faces;
    njPushMatrix(0);
    njUnitMatrix(0);
    njCnkModDrawModel(&shadow);
    njPopMatrix(1);
}
