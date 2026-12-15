/* a prop whose motion a hit plays once, holding its last frame. the
 * includer defines UPDATE, the function's name, and PREPARE, the prepare
 * it calls. it may define MIRROR, which sets scale_z's sign by the side
 * the hit's normal lies on. stage2_mirror_axis, turned by the prop's yaw,
 * divides the sides. a MIRROR prop's first hit must carry a CapsuleHit */
typedef OnceProp ActiveProp;
#include "stages/prop_animation.h"

#ifdef __MWERKS__
static inline int frame_count(register unsigned short count)
{
    register int frames;
    /* clang-format off */
    asm {
        EXTU.W count, R2
        MOV R2, frames
    }
    /* clang-format on */
    return frames;
}

static inline float *once_frame(register OnceProp *prop, register int offset)
{
    register float *frame;
    /* clang-format off */
    asm {
        MOV prop, R3
        ADD offset, R3
        MOV R3, frame
    }
    /* clang-format on */
    return frame;
}

static inline void set_once_state(register OnceProp *prop, register int state,
                                  register int offset)
{
    /* clang-format off */
    asm {
        MOV state, R2
        MOV.L R2, @(offset,prop)
    }
    /* clang-format on */
}

#define ONCE_FRAME(p) once_frame(p, PROP_OFFSET(frame))
#define SET_STATE(p, value) set_once_state(p, value, PROP_OFFSET(state))
#else
#define frame_count(count) (count)
#define ONCE_FRAME(p) (&(p)->frame)
#define SET_STATE(p, value) ((p)->state = (value))
#endif

#ifdef MIRROR
#ifdef __MWERKS__
#define MIRROR_SCALE(p) (*once_frame(p, PROP_OFFSET(scale_z)))

static inline void copy_axis(register Vec3 *out, register Vec3 *axis)
{
    /* clang-format off */
    asm {
        MOV axis, R5
        MOV.L @R5, R3
        MOV out, R6
        MOV.L @(4,R5), R2
        MOV.L R3, @R6
        MOV.L R2, @(4,R6)
        MOV.L @(8,R5), R2
        MOV.L R2, @(8,R6)
    }
    /* clang-format on */
}
#else
#define copy_axis(out, axis) (*(out) = *(axis))
#define MIRROR_SCALE(p) ((p)->scale_z)
#endif
#endif

void UPDATE(OnceProp *prop)
{
#ifdef MIRROR
    Vec3 axis, direction;
    copy_axis(&axis, &stage2_mirror_axis);
#endif
    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits) {
#ifdef MIRROR
            Vec3 *normal = &((CapsuleHit *)prop->hits->data)->normal;
            float cross, side;
            njPushMatrix(0);
            njUnitMatrix(0);
            rotate_y(prop->rotation.y);
            transform_vector(&axis, &direction);
            njPopMatrix(1);
            cross = normal->z * direction.x - normal->x * direction.z;
            side = cross > 0 ? 1.0F : -1.0F;
            MIRROR_SCALE(prop) = side;
            RESET_FRAME(prop);
#endif
            PLAY_PROP_SOUND(prop, 16);
            SET_STATE(prop, HIT_MOTION_PLAY);
        }
        PREPARE(prop);
        break;
    case HIT_MOTION_PLAY: {
        float *frame = ONCE_FRAME(prop);
        float *speed = PROP_FLOAT(prop, speed);
        float last;
        *frame += *speed;
        last = frame_count(prop->motion->frames) + (-1.0F);
        if (*frame > last) {
            *frame = last;
            SET_STATE(prop, HIT_MOTION_HOLD);
        }
        PREPARE(prop);
        break;
    }
    case HIT_MOTION_HOLD:
        PREPARE(prop);
        break;
    case HIT_MOTION_REMOVE:
        delete_task(&prop->task);
        break;
    }
    update_prop_sound(prop);
}
