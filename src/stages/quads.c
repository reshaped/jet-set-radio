#include "stages/view.h"
#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "motion/vector.h"
#include "stages/resources.h"
#include "stages/quads.h"
#include "collision/contact.h"

void prepare_quads(CellQuad **list);

void set_stage_quads(void (*callback)(unsigned, int), CellQuad **list)
{
    stage_quad_callback = callback ? callback : 0;
    stage_quads = list;
    prepare_quads(list);
}

void prepare_quads(CellQuad **list)
{
    while (*list) {
        prepare_quad(*list);
        ++list;
    }
}

#pragma opt_unroll_loops off
void prepare_quad(CellQuad *q)
{
    unsigned i;
    float dist[4], max;
    float cx, cy, cz;
    float x, y, z;

    cx = (q->corners[0].x + q->corners[1].x + q->corners[2].x +
          q->corners[3].x) /
         4.0F;
    cy = (q->corners[0].y + q->corners[1].y + q->corners[2].y +
          q->corners[3].y) /
         4.0F;
    cz = (q->corners[0].z + q->corners[1].z + q->corners[2].z +
          q->corners[3].z) /
         4.0F;
    for (i = 0; i < 4; ++i) {
        x = q->corners[i].x - cx;
        y = q->corners[i].y - cy;
        z = q->corners[i].z - cz;
        dist[i] = x * x + y * y + z * z;
    }
    max = dist[0];
    for (i = 1; i < 4; ++i) {
        if (dist[i] > max) {
            max = dist[i];
        }
    }
    q->center.x = cx;
    q->center.y = cy;
    q->center.z = cz;
    q->radius_squared = max * 1.2F;
}

int update_stage_quads(void)
{
    Line line;
    unsigned area;
    unsigned i;
    CellQuad **list;
    int result;

    area = stage_area;
    list = stage_quads;
    line.origin.x = stage_previous_reference.x;
    line.origin.y = stage_previous_reference.y;
    line.origin.z = stage_previous_reference.z;
    line.direction.x = stage_reference_point.x - line.origin.x;
    line.direction.y = stage_reference_point.y - line.origin.y;
    line.direction.z = stage_reference_point.z - line.origin.z;
    stage_previous_reference.x = stage_reference_point.x;
    stage_previous_reference.y = stage_reference_point.y;
    stage_previous_reference.z = stage_reference_point.z;

    i = 0;
    if (list) {
        while (*list) {
            if ((*list)->area == area || (*list)->area == QUAD_ANY_AREA) {
                if (in_quad_bounds(*list, &line)) {
                    result = quad_intersection(*list, &line);
                    if (result && stage_quad_callback) {
                        stage_quad_callback(i, result);
                    }
                }
            }
            ++list;
            ++i;
        }
    }
    return -1;
}

int in_quad_bounds(CellQuad *q, Line *line)
{
    float x = line->origin.x - q->center.x;
    float y = line->origin.y - q->center.y;
    float z = line->origin.z - q->center.z;

    if (x * x + y * y + z * z > q->radius_squared) {
        return 0;
    }
    x += line->direction.x;
    y += line->direction.y;
    z += line->direction.z;
    return x * x + y * y + z * z <= q->radius_squared;
}

int quad_intersection(CellQuad *q, Line *line)
{
    Vec3 point;
    Plane plane;
    Vec3 offsets[4], normals[4];
    float a, b, c, d;

    plane.point.x = q->corners[0].x;
    plane.point.y = q->corners[0].y;
    plane.point.z = q->corners[0].z;
    plane.normal.x = q->normal.x;
    plane.normal.y = q->normal.y;
    plane.normal.z = q->normal.z;
    if (line->direction.x == 0 && line->direction.y == 0 &&
        line->direction.z == 0) {
        return 0;
    }
    njDistanceL2PL(line, &plane, &point);
    offsets[0].x = point.x - line->origin.x;
    offsets[0].y = point.y - line->origin.y;
    offsets[0].z = point.z - line->origin.z;
    offsets[1].x = line->direction.x - offsets[0].x;
    offsets[1].y = line->direction.y - offsets[0].y;
    offsets[1].z = line->direction.z - offsets[0].z;
    if (njInnerProduct(&offsets[0], &offsets[1]) < 0) {
        return 0;
    }

    /* the quad's edge runs through corners 0, 1, 3 and 2 in that order */
    offsets[0].x = q->corners[0].x - point.x;
    offsets[0].y = q->corners[0].y - point.y;
    offsets[0].z = q->corners[0].z - point.z;
    offsets[1].x = q->corners[1].x - point.x;
    offsets[1].y = q->corners[1].y - point.y;
    offsets[1].z = q->corners[1].z - point.z;
    offsets[2].x = q->corners[3].x - point.x;
    offsets[2].y = q->corners[3].y - point.y;
    offsets[2].z = q->corners[3].z - point.z;
    offsets[3].x = q->corners[2].x - point.x;
    offsets[3].y = q->corners[2].y - point.y;
    offsets[3].z = q->corners[2].z - point.z;

    njOuterProduct(&offsets[0], &offsets[1], &normals[0]);
    njOuterProduct(&offsets[1], &offsets[2], &normals[1]);
    njOuterProduct(&offsets[2], &offsets[3], &normals[2]);
    njOuterProduct(&offsets[3], &offsets[0], &normals[3]);
    a = njInnerProduct(&normals[0], &normals[1]);
    b = njInnerProduct(&normals[1], &normals[2]);
    c = njInnerProduct(&normals[2], &normals[3]);
    d = njInnerProduct(&normals[3], &normals[0]);
    if (!((a < 0 && b < 0 && c < 0 && d < 0) ||
          (a > 0 && b > 0 && c > 0 && d > 0))) {
        return 0;
    }
    if (njInnerProduct(&q->normal, &line->direction) > 0) {
        return QUAD_FORWARD;
    }
    return QUAD_BACKWARD;
}
