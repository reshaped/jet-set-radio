#include "stages/view.h"
#include "stages/directional_prop.h"
#include "stages/shibuya/hit_prop.h"

typedef DirectionalProp ActiveProp;
#include "stages/prop_animation.h"
#include "stages/prop_axis.h"

#define PREPARE PROP(prepare)
#define UPDATE PROP(update)
#if TWO_WAY
#define SOUND_BANK(p) ((p)->sound_bank)
#else
#define SOUND_BANK(p) BANK_STAGE_SHOT
#endif

#ifdef __MWERKS__
#if TWO_WAY
static inline float *mirror_scale(register ActiveProp *prop,
                                  register int offset)
{
    register float *scale;
    /* clang-format off */
    asm {
        MOV prop, R3
        ADD offset, R3
        MOV R3, scale
    }
    /* clang-format on */
    return scale;
}
#define MIRROR_SCALE(p) (*mirror_scale(p, PROP_OFFSET(scale.z)))
#endif
#else
#define MIRROR_SCALE(p) ((p)->scale.z)
#endif

/* direction is axis turned by the prop's yaw. cross is the Y component of the
 * stage velocity crossed with direction. a one-way prop takes the hit only
 * when cross is positive. a two-way prop takes every hit, with Z scale 1 when
 * cross is positive and -1 otherwise */
static inline int accept_direction(DirectionalProp *prop, Vec3 *axis)
{
    Vec3 direction;
    Vec3 *velocity = get_stage_velocity();
    float cross;
    njPushMatrix(0);
    njUnitMatrix(0);
    rotate_y(prop->rotation.y);
    transform_vector(axis, &direction);
    njPopMatrix(1);
    cross = velocity->z * direction.x - velocity->x * direction.z;
#if TWO_WAY
    {
        float side = cross > 0 ? 1.0F : -1.0F;
        MIRROR_SCALE(prop) = side;
    }
    return 1;
#else
    return cross > 0;
#endif
}

#include "stages/prop_animation.inc"
