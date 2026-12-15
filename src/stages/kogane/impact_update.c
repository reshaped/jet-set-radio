#include "timing.h"
#include "stages/kogane/impact.h"
#include "draw/matrix.h"

typedef ImpactProp ActiveProp;
#define KEEP_CROSS
#include "stages/impact_direction.h"

/* under CodeWarrior, this file reaches ticks, rotation.x and rotation_step.x
 * through asm, which fixes the registers the original uses. the other arm
 * spells the same accesses plainly */
#ifdef __MWERKS__
static inline float *impact_ticks(register ImpactProp *prop,
                                  register int offset)
{
    register float *field;
    /* clang-format off */
    asm {
        MOV offset, R3
        MOV prop, R2
        ADD R3, R2
        MOV R2, field
    }
    /* clang-format on */
    return field;
}

static inline void rotate_prop(register ImpactProp *prop,
                               register int angle_offset,
                               register int step_offset)
{
    /* clang-format off */
    asm {
        MOV angle_offset, R6
        MOV R6, R0
        MOV.L @(R0,prop), R5
        MOV step_offset, R0
        MOV.L @(R0,prop), R4
        MOV R6, R0
        ADD R4, R5
        MOV.L R5, @(R0,prop)
    }
    /* clang-format on */
}

#define STEP_ROTATION(p)                                                       \
    rotate_prop(p, PROP_OFFSET(rotation.x), PROP_OFFSET(rotation_step.x))
#define IMPACT_TICKS(p) impact_ticks(p, PROP_OFFSET(ticks))
#else
#define STEP_ROTATION(p) ((p)->rotation.x += (p)->rotation_step.x)
#define IMPACT_TICKS(p) (&(p)->ticks)
#endif

/* PERPENDICULAR_TOLERANCE is 30 degrees. the swing turns SWING_SPEED angle
 * units a thirtieth of a second. it holds once its ticks pass SWING_TIME
 * thirtieths of a second. at 30 ticks a second it turns 11 times, 13200 in all.
 * at 25 it turns 10 times, 14400 */
#define PERPENDICULAR_TOLERANCE 0x1555
#define SWING_SPEED 1200.0F
#define SWING_TIME 9.86F

void update_impact_prop(ImpactProp *prop)
{
    PropDirections directions;
    Vec3 *velocity;
    float cross;

    copy_axis(&directions.axis, &impact_axis);
    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
            velocity = get_stage_velocity();
            njPushMatrix(0);
            njUnitMatrix(0);
            rotate_y(prop->rotation.y);
            transform_vector(&directions.axis, &directions.facing);
            njPopMatrix(1);
            {
                float vz = velocity_z(&velocity->z);
                float vx = velocity->x;
                float product = vz * FACING(directions, x);
                cross = product - vx * FACING(directions, z);
            }
            if (impact_absolute()(cross) >
                fabsf(njCos(PERPENDICULAR_TOLERANCE))) {
#ifdef __MWERKS__
                set_prop_word(prop, PROP_OFFSET(rotation_step.x),
                              cross > 0 ? -(SWING_SPEED * MOTION_STEP)
                                        : (SWING_SPEED * MOTION_STEP));
#else
                prop->rotation_step.x = cross > 0 ? -(SWING_SPEED * MOTION_STEP)
                                                  : (SWING_SPEED * MOTION_STEP);
#endif
                *SWING_AT(prop, ticks) = 0;
                PLAY_PROP_SOUND(prop, 17);
                SET_STATE(prop, HIT_MOTION_PLAY);
            }
        }
        break;
    case HIT_MOTION_PLAY:
        STEP_ROTATION(prop);
        if (*IMPACT_TICKS(prop) > SWING_TIME / MOTION_STEP) {
            SET_STATE(prop, HIT_MOTION_HOLD);
        }
        ++*SWING_AT(prop, ticks);
        break;
    case HIT_MOTION_HOLD:
        break;
    }
    update_prop_sound(prop);
    prepare_impact_prop(prop);
}
