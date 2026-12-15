#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

/* the view direction's turn about y is 0 where vx * vx + vz * vz is this or
 * less */
#define NO_YAW_LENGTH2_MAX 1.0e-6F

void njPointCameraInterest(NJS_CAMERA *c, Float x, Float y, Float z)
{
    Float sin_roll;
    Float cos_roll;
    Float inv_distance;
    Float xz_length2;
    Float xz_length;
    Float inv_length;
    /* the direction's pitch is its turn from the xz plane toward -y, and its
     * yaw its turn about y from +z toward +x */
    Float cos_pitch;
    Float sin_pitch;
    Float inv_xz_length;
    Float cos_yaw;
    Float sin_yaw;

    c->vx = x - c->px;
    c->vy = y - c->py;
    c->vz = z - c->pz;
    inv_distance = fsrra((c->vx * c->vx) + (c->vy * c->vy) + (c->vz * c->vz));
    c->vx *= inv_distance;
    c->vy *= inv_distance;
    c->vz *= inv_distance;
    xz_length2 = (c->vx * c->vx) + (c->vz * c->vz);
    xz_length = _builtin_sqrtf(xz_length2);
    inv_length = fsrra(xz_length2 + (c->vy * c->vy));
    cos_pitch = xz_length * inv_length;
    sin_pitch = -c->vy * inv_length;
    if (xz_length2 > NO_YAW_LENGTH2_MAX) {
        inv_xz_length = fsrra(xz_length2);
        cos_yaw = c->vz * inv_xz_length;
        sin_yaw = c->vx * inv_xz_length;
    } else {
        cos_yaw = 1.0F;
        sin_yaw = 0.0F;
    }
    fsca(c->roll, &sin_roll, &cos_roll);
    /* @bug lx.x's sin_roll * sin_pitch * sin_yaw and ly.x's
     * cos_roll * sin_pitch * sin_yaw each have the wrong sign. lx and ly are
     * perpendicular to the view direction only where its x or its y is 0 */
    c->lx.x = (sin_roll * sin_pitch * sin_yaw) - (cos_roll * cos_yaw);
    c->lx.y = -sin_roll * cos_pitch;
    c->lx.z = (cos_roll * sin_yaw) - (sin_roll * sin_pitch * cos_yaw);
    c->ly.x = (-cos_roll * sin_pitch * sin_yaw) - (sin_roll * cos_yaw);
    c->ly.y = cos_roll * cos_pitch;
    c->ly.z = (sin_roll * sin_yaw) + (cos_roll * sin_pitch * cos_yaw);
}
