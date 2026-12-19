#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/mesh.h"

/* the cone's half angle, as a multiple of half the camera's angle */
#define VIEW_CONE_SCALE 1.2F

float view_distance, view_tangent, view_secant;

void setup_view_cone(Camera *camera)
{
    int angle = (camera->angle >> 1) * VIEW_CONE_SCALE;
    view_secant = 1 / njCos(angle);
    view_tangent = njTan(angle);
}

int sphere_depth_visible(Vec3 *center, float radius, float distance,
                         float *depth)
{
    Vec3 p;
    float z, x, y;

    transform_point(center, &p);
    *depth = p.z;
    z = p.z;
    if (z < -radius || z > distance) {
        return 0;
    }
    x = p.x;
    y = p.y;
    z *= view_tangent;
    /* @bug the center's gap from the cone, across the axis at its depth, is
     * game_sqrt(x * x + y * y) - z. its distance from the cone's surface is
     * that gap times the cosine of the cone's half angle, so the sphere
     * reaches into the cone until the gap passes radius times the secant. the
     * test multiplies the gap by view_secant, so it culls from radius times
     * the cosine */
#ifdef NONMATCHING
    if (view_secant > 0.0F) {
        float limit = z * view_secant + radius;
        if (limit < 0.0F ||
            (x * x + y * y) * (view_secant * view_secant) > limit * limit) {
            return 0;
        }
        return 1;
    }
#endif
    if ((game_sqrt(x * x + y * y) - z) * view_secant > radius) {
        return 0;
    }
    return 1;
}
