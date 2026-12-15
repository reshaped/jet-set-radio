#include "selector.h"
#include "input/peripheral.h"
#include "input/input.h"

enum { STICK_THRESHOLD = 32 };

static inline void read_pad(unsigned *buttons, unsigned device)
{
    const Peripheral *pad = pdGetPeripheral(device);

    *buttons |= pad->press;
    if (pad->x1 > STICK_THRESHOLD) {
        *buttons |= PAD_RIGHT;
    } else if (pad->x1 < -STICK_THRESHOLD) {
        *buttons |= PAD_LEFT;
    }
    if (pad->on || pad->r || pad->l || pad->x1 || pad->y1) {
        idle_ticks = 0;
    }
}

void read_selector_buttons(unsigned *buttons)
{
    *buttons = 0;
    ++idle_ticks;
    read_pad(buttons, CONTROLLER_A);
    read_pad(buttons, CONTROLLER_B);
    read_pad(buttons, CONTROLLER_C);
    read_pad(buttons, CONTROLLER_D);

    if (*buttons & PAD_RIGHT) {
        if (right_held) {
            *buttons &= ~PAD_RIGHT;
        }
        right_held = 1;
    } else {
        right_held = 0;
    }
    if (*buttons & PAD_LEFT) {
        if (left_held) {
            *buttons &= ~PAD_LEFT;
        }
        left_held = 1;
    } else {
        left_held = 0;
    }
}

#define RESET_HELD(held)                                                       \
    (((held) & PAD_A) && ((held) & PAD_B) && ((held) & PAD_X) &&               \
     ((held) & PAD_Y) && ((held) & PAD_START))

int selector_exit_requested(void)
{
    unsigned held;

    held = pdGetPeripheral(CONTROLLER_A)->on;
    if (RESET_HELD(held)) {
        return 1;
    }
    held = pdGetPeripheral(CONTROLLER_B)->on;
    if (RESET_HELD(held)) {
        return 1;
    }
    held = pdGetPeripheral(CONTROLLER_C)->on;
    if (RESET_HELD(held)) {
        return 1;
    }
    held = pdGetPeripheral(CONTROLLER_D)->on;
    if (RESET_HELD(held)) {
        return 1;
    }
    return 0;
}
