#include "player/player_input.h"
#include "system/byte.h"

float player_stick_length(Task *task)
{
    float length;

    if (task) {
        length = load_u8(&INPUT(task)->current.length) * (1.0F / 255.0F);
    } else {
        length = 0.0F;
    }
    return length;
}
