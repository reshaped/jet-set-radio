#ifndef JGR_SCRIPT_MOTION_H
#define JGR_SCRIPT_MOTION_H

#include "motion/vec3.h"
#include "player/player_motion.h"

/* the curve a blend into clip id follows, or null for a linear blend. it holds
 * SCRIPT_CURVE_POINTS control points of the weight, in x. the event skater
 * and the partner have copies of their own */
Vec3 *script_player_curve(int id);
Vec3 *script_partner_curve(int id);

/* define name(skater), which returns 1 when skater->motion_id takes
 * PLAYER_MODEL_ALTERNATE. those clips are 129 through 156 and the spray
 * clips */
/* clang-format off */
#define DEFINE_ALTERNATE_CLIP_TEST(name, type)                                  \
    int name(type *skater)                                                    \
    {                                                                         \
        switch (skater->motion_id) {                                          \
        case 129: case 130: case 131: case 132: case 133: case 134: case 135: \
        case 136: case 137: case 138: case 139: case 140: case 141: case 142: \
        case 143: case 144: case 145: case 146: case 147: case 148: case 149: \
        case 150: case 151: case 152: case 153: case 154: case 155: case 156: \
        case CLIP_SPRAY_FORWARD: case CLIP_SPRAY_LOW: case CLIP_SPRAY_HIGH:   \
        case CLIP_SPRAY_BACK_LEFT: case CLIP_SPRAY_BACK_RIGHT:                \
        case CLIP_SPRAY_LEFT: case CLIP_SPRAY_RIGHT:                          \
            return 1;                                                         \
        }                                                                     \
        return 0;                                                             \
    }
/* clang-format on */

/* the curve a blend into clip id follows, or null for a linear blend. it is
 * ease_out for clip 19, 23, 27, 31 or 64, ease_in for the clip after each, and
 * null for any other */
static inline Vec3 *script_motion_curve(int id, Vec3 *ease_in, Vec3 *ease_out)
{
    Vec3 *curve = 0;
    switch (id) {
    case 19:
    case 23:
    case 27:
    case 31:
    case 64:
        curve = ease_out;
        break;
    case 20:
    case 24:
    case 28:
    case 32:
    case 65:
        curve = ease_in;
        break;
    case 18:
    case 21:
    case 22:
    case 25:
    case 26:
    case 29:
    case 30:
    case 33:
    case 63:
    case 66:
        break;
    }
    return curve;
}

#endif
