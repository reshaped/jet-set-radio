#include "motion/vector.h"
#include "collision/body_model.h"

static inline void subtract(Vec3 *out, Vec3 *a, Vec3 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* each pair of edges from corner 0 crosses into the normal of a face there.
 * those from corner 6 give the other three */
int point_in_body_box(BodyBox *box, Vec3 *point)
{
    Vec3 edges[6], near_corner, far_corner, normals[6];

    subtract(&edges[0], &box->corners[1], &box->corners[0]);
    subtract(&edges[1], &box->corners[3], &box->corners[0]);
    subtract(&edges[2], &box->corners[4], &box->corners[0]);
    subtract(&edges[3], &box->corners[2], &box->corners[6]);
    subtract(&edges[4], &box->corners[5], &box->corners[6]);
    subtract(&edges[5], &box->corners[7], &box->corners[6]);

    njOuterProduct(&edges[1], &edges[0], &normals[0]);
    njOuterProduct(&edges[0], &edges[2], &normals[1]);
    njOuterProduct(&edges[2], &edges[1], &normals[2]);
    njOuterProduct(&edges[4], &edges[3], &normals[3]);
    njOuterProduct(&edges[5], &edges[4], &normals[4]);
    njOuterProduct(&edges[3], &edges[5], &normals[5]);

    subtract(&near_corner, &box->corners[0], point);
    subtract(&far_corner, &box->corners[6], point);
    if (njInnerProduct(&near_corner, &normals[0]) < 0) {
        return 0;
    }
    if (njInnerProduct(&near_corner, &normals[1]) < 0) {
        return 0;
    }
    if (njInnerProduct(&near_corner, &normals[2]) < 0) {
        return 0;
    }
    if (njInnerProduct(&far_corner, &normals[4]) < 0) {
        return 0;
    }
    if (njInnerProduct(&far_corner, &normals[5]) < 0) {
        return 0;
    }
    /* @bug the last test should use normals[3], the face through corners 2,
     * 5 and 6. the original reads normals[6], one past the array. CodeWarrior's
     * frame keeps far_corner there, so the test takes far_corner's dot with
     * itself. that is never below 0, so the face never rejects a point. the
     * port reads normals[3]. any other build takes far_corner's dot with
     * itself, as the original does */
#ifdef NONMATCHING
    if (njInnerProduct(&far_corner, &normals[3]) < 0)
#elif defined(__MWERKS__)
    if (njInnerProduct(&far_corner, &normals[6]) < 0)
#else
    if (njInnerProduct(&far_corner, &far_corner) < 0)
#endif
        return 0;
    return 1;
}

int point_in_body_sphere(BoundingSphere *sphere, Vec3 *point)
{
    Vec3 delta;
    delta.x = point->x - sphere->center.x;
    delta.y = point->y - sphere->center.y;
    delta.z = point->z - sphere->center.z;
    return njScalor2(&delta) < sphere->radius * sphere->radius;
}
