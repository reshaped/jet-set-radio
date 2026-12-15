#include "stages/view.h"
#include "motion/math.h"
#include "stages/shibuya/track.h"

typedef DirectionalProp ActiveProp;
#include "stages/prop_animation.h"

/* under CodeWarrior, angle_function loads game_angle's address into R2 and
 * set_prop_word stores the yaw, as the original does */
#ifdef __MWERKS__
typedef int (*AngleFunction)(float, float);

static inline AngleFunction angle_function(void)
{
    register AngleFunction angle;
    /* clang-format off */
    asm {
        MOV.L game_angle, R2
        MOV R2, angle
    }
    /* clang-format on */
    return angle;
}
#endif

static inline void face_velocity(DirectionalProp *prop)
{
    Vec3 *velocity = get_stage_velocity();
#ifdef __MWERKS__
    set_prop_word(prop, PROP_OFFSET(rotation.y),
                  angle_function()(velocity->z, -velocity->x));
#else
    prop->rotation.y = game_angle(velocity->z, -velocity->x);
#endif
}

#define UPDATE update_stage1_track
#define PREPARE prepare_stage1_track
#define SOUND_BANK(p) BANK_STAGE_SHOT
#include "stages/prop_animation.inc"
