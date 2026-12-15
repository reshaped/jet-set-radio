#include "timing.h"
#include "hud/trick_display.h"
#include "game.h"

#define SELECT_NAME(group, count)                                              \
    if (index < (count)) {                                                     \
        name->text = group##_names[language][index];                           \
    } else {                                                                   \
        for (;;) {                                                             \
        }                                                                      \
    }

void init_trick_name(TrickName *name, unsigned packed_kind_index)
{
    int index, kind;

    name->state = TRICK_SLIDE_IN;
    name->index = index = packed_kind_index & 0xffff;
    name->kind = kind = packed_kind_index >> 16;
    name->x = TRICK_START_X;
    name->y = TRICK_LABEL_Y;
    name->z = TRICK_Z;
    name->timer = TRICK_SLIDE_TICKS;
    name->hold = TRICK_NAME_HOLD_TICKS;

    switch (kind) {
    case TRICK_GRIND:
        SELECT_NAME(grind, GRIND_NAME_COUNT)
        break;
    case TRICK_GRIND_ALT:
        SELECT_NAME(grind_alt, GRIND_NAME_COUNT)
        break;
    case TRICK_AIR:
    case TRICK_DOUBLE_AIR:
        SELECT_NAME(air, AIR_NAME_COUNT)
        break;
    case TRICK_WALL_RIDE:
        SELECT_NAME(wall, 1)
        break;
    case TRICK_SPIN:
        SELECT_NAME(spin, 1)
        break;
    case TRICK_TURN:
        SELECT_NAME(turn, 1)
        name->hold = TRICK_SHORT_HOLD_TICKS;
        break;
    default:
        for (;;) {
        }
    }
}
