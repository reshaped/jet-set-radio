#include "enemy/enemy_tracking.h"
#include "motion/mesh.h"
#include "camera/view.h"
#include "draw/ninja_state.h"
#include "motion/angles.h"
#include "motion/enemy_view.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "motion/motion.h"
#include "draw/material.h"
#include "collision/query.h"

enum {
    ENEMY_DRAW_FLAGS = NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW |
                       NJD_CONTROL_3D_CNK_CONSTANT_ATTR
};

#define OUT_OF_VIEW (-1.0F)
/* ENEMY_CONE_SCALE and NEAR_WIDENING are multiples of the field of view */
#define ENEMY_CONE_SCALE 1.1F
#define NEAR_RANGE 100.0F
#define NEAR_RANGE_INVERSE 0.01F
#define NEAR_WIDENING 0.5F

float enemy_view_distance(Vec3 *position, float max_distance)
{
    Vec3 delta;
    float distance, cone_scale, projection, length;
    float dx, dy, dz;
    int angle;

    delta.x = position->x - current_camera.position.x;
    delta.y = position->y - current_camera.position.y;
    delta.z = position->z - current_camera.position.z;
    distance = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (distance > max_distance * max_distance) {
        return OUT_OF_VIEW;
    }
    if (distance == 0.0F) {
        return 0.0F;
    }
    distance = game_sqrt(distance);
    cone_scale = ENEMY_CONE_SCALE;
    if (distance < NEAR_RANGE) {
        cone_scale += (1.0F - distance * NEAR_RANGE_INVERSE) * NEAR_WIDENING;
    }
    projection = vector_dot(&current_camera.direction, &delta);
    if (projection < 0.0F) {
        return OUT_OF_VIEW;
    }
    dx = current_camera.direction.x;
    dy = current_camera.direction.y;
    dz = current_camera.direction.z;
    length = game_sqrt(dx * dx + dy * dy + dz * dz);
    if (length == 0.0F) {
        angle = 0;
    } else {
#ifdef NONMATCHING
        /* rounding can take the cosine outside [-1, 1], game_acos's domain. the
         * port clamps it */
        float cosine = projection / (length * distance);
        if (cosine > 1.0F) {
            cosine = 1.0F;
        } else if (cosine < -1.0F) {
            cosine = -1.0F;
        }
        angle = game_acos(cosine);
#else
        angle = game_acos(projection / (length * distance));
#endif
    }
    if (angle * 2.0F > current_camera.angle * cone_scale) {
        return OUT_OF_VIEW;
    }
    return distance;
}

int set_enemy_fade(BoundingSphere *sphere, float start, float end)
{
    float depth;
    if (!sphere_depth_visible(&sphere->center, sphere->radius, end, &depth)) {
        return ENEMY_CULLED;
    }
    if (depth < start) {
        njControl3D(ENEMY_DRAW_FLAGS);
        njSetConstantAttr(-1, NJD_FST_UA);
        return ENEMY_FULL_DETAIL;
    }
    /* the offset material's alpha runs from 0 at start to -1 at end. at -1 it
     * takes all of the enemy's alpha away */
    njControl3D(ENEMY_DRAW_FLAGS | NJD_CONTROL_3D_OFFSET_MATERIAL);
#ifdef NONMATCHING
    /* where start is end, the port takes -1. the original divides zero by zero
     * there */
    enemy_fade_material.alpha =
        (end != start) ? (start - depth) / (end - start) : -1.0F;
#else
    enemy_fade_material.alpha = (start - depth) / (end - start);
#endif
    set_constant_material(&enemy_fade_material);
    njSetConstantAttr(-1, NJD_FST_UA);
    return ENEMY_FADING;
}

int set_enemy_detail_fade(BoundingSphere *sphere, float near, float start,
                          float end)
{
    float depth;
    if (!sphere_depth_visible(&sphere->center, sphere->radius, end, &depth)) {
        return ENEMY_CULLED;
    }
    if (depth < start) {
        njControl3D(ENEMY_DRAW_FLAGS);
        njSetConstantAttr(-1, NJD_FST_UA);
        if (depth < near) {
            return ENEMY_FULL_DETAIL;
        }
        return ENEMY_LOW_DETAIL;
    }
    njControl3D(ENEMY_DRAW_FLAGS | NJD_CONTROL_3D_OFFSET_MATERIAL);
#ifdef NONMATCHING
    enemy_detail_fade_material.alpha =
        (end != start) ? (start - depth) / (end - start) : -1.0F;
#else
    enemy_detail_fade_material.alpha = (start - depth) / (end - start);
#endif
    set_constant_material(&enemy_detail_fade_material);
    njSetConstantAttr(-1, NJD_FST_UA);
    return ENEMY_FADING;
}

int signed_angle_difference(int from, int to)
{
    return (short)(to - from);
}
