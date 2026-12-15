#include "runtime.h"
#include "motion/aim.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/motion.h"
#include "draw/matrix.h"

/* two components both below this in magnitude give no angle */
#define DEAD_ZONE 0.1F

void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    Vec3 local;
    int yaw, pitch;

    if (fabsf(delta->x) < DEAD_ZONE && fabsf(delta->z) < DEAD_ZONE) {
        return;
    }

    njPushMatrixEx();
    njUnitMatrix(0);
    yaw = game_angle(delta->x, delta->z);
    rotate_y(-yaw);
    transform_vector(delta, &local);
    pitch = game_angle(local.y, fabsf(local.z));
    angles->x = step_angle(angles->x, pitch, limit);
    angles->y = step_angle(angles->y, yaw, limit);
    angles->z = 0;
    njPopMatrixEx();
}

void align_to_normal(Angles *angles, Vec3 *normal)
{
    Vec3 local;
    if (fabsf(normal->y) < DEAD_ZONE && fabsf(normal->z) < DEAD_ZONE) {
        return;
    }

    njPushMatrixEx();
    njUnitMatrix(0);
    angles->x = game_angle(-normal->z, normal->y);
    rotate_x(angles->x);
    transform_vector(normal, &local);
    angles->z = -game_angle(local.x, local.y);
    njPopMatrixEx();
}
