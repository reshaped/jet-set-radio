/* a prop whose motion the skater's hit plays through once, after which it
 * rearms. the includer defines UPDATE, PREPARE and SOUND_BANK(p), and
 * accept_direction to judge the hit when it defines PROP_AXIS */
#include "timing.h"
#include "stages/prop_animation.h"

#ifdef __MWERKS__
#define SET_STATE(p, state_value)                                              \
    set_prop_word(p, PROP_OFFSET(state), state_value)
#else
#define SET_STATE(p, state_value) ((p)->state = (state_value))
#endif

#ifdef KEY_MOTION
#define LAST_FRAME(p) ((p)->track->frames - 1)
#define FINISH_MOTION(p, current) RESET_FRAME(p)
#else
#define LAST_FRAME(p) ((p)->motion->frames - 1)
#define FINISH_MOTION(p, current) (*(current) = 0.0F)
#endif

static inline void start_prop_motion(ActiveProp *prop)
{
    RESET_FRAME(prop);
    SET_STATE(prop, HIT_MOTION_PLAY);
    PLAY_PROP_SOUND(prop, SOUND_BANK(prop));
}

void UPDATE(ActiveProp *prop)
{
#ifdef PROP_AXIS
    Vec3 axis;
    copy_axis(&axis, &PROP_AXIS);
#endif
    switch (prop->state) {
    case HIT_MOTION_IDLE:
        if (prop->hits && prop->hits->id == TASK_PLAYER) {
#ifdef PROP_AXIS
            if (accept_direction(prop, &axis)) {
                start_prop_motion(prop);
            }
#else
#ifdef KEY_MOTION
            face_velocity(prop);
#endif
            start_prop_motion(prop);
#endif
        }
        PREPARE(prop);
        break;
    case HIT_MOTION_PLAY: {
        float *frame = PROP_FLOAT(prop, frame);
        *frame += MOTION_STEP;
        if (*frame > LAST_FRAME(prop)) {
            FINISH_MOTION(prop, frame);
            SET_STATE(prop, HIT_MOTION_IDLE);
        }
        PREPARE(prop);
        break;
    }
    }
    update_prop_sound(prop);
}
