#include "input/input.h"

unsigned stick_direction(int pad_index)
{
    unsigned direction = 0;
    if (sticks[pad_index].x > 0) {
        direction |= STICK_DIR_POS_X;
    } else if (sticks[pad_index].x < 0) {
        direction |= STICK_DIR_NEG_X;
    }

    if (sticks[pad_index].y > 0) {
        direction |= STICK_DIR_VERTICAL;
    } else if (sticks[pad_index].y < 0) {
        direction |= STICK_DIR_VERTICAL;
    }
    return direction;
}
