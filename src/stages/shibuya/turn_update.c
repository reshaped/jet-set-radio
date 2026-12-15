#include "timing.h"
#include "stages/view.h"
#include "stages/shibuya/turn_prop.h"
#include "stages/shibuya/hit_prop.h"

typedef TurnProp ActiveProp;
#include "stages/impact_direction.h"

/* the skater's hit starts the motion only while the skater's speed is over
 * TURN_MIN_SPEED. the skater's XZ velocity across the prop's axis must also
 * be over TURN_MIN_CROSS_SPEED, the cosine of 30 degrees. nothing normalizes
 * the velocity, so this bounds a speed, not the hit's angle */
#define TURN_MIN_SPEED 0.75F
#define TURN_MIN_CROSS_SPEED fabsf(njCos(0x1555))

void update_turn_prop(TurnProp *prop)
{
    PropDirections directions;
    Vec3 *velocity;
    float cross;

    copy_axis(&directions.axis, &stage1_turn_axis);
    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER &&
            get_stage_speed() > TURN_MIN_SPEED) {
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
            if (impact_absolute()(cross) > TURN_MIN_CROSS_SPEED) {
                *SWING_FIELD(prop, scale) = 1;
                RESET_FRAME(prop);
                PLAY_PROP_SOUND(prop, BANK_STAGE_SHOT);
                SET_STATE(prop, HIT_MOTION_PLAY);
            }
        }
        break;
    case HIT_MOTION_PLAY: {
        float *frame = PROP_FLOAT(prop, frame);
        *frame += MOTION_STEP;
        if (*frame > prop->motion->frames - 1) {
            *frame = 0;
            SET_STATE(prop, HIT_MOTION_IDLE);
        }
        break;
    }
    }
    update_prop_sound(prop);
    prepare_turn_prop(prop);
}
