#include "input/input.h"
#include "input/peripheral.h"
#include "motion/math.h"

enum { DEVICE_BYTES = 2048, MAPLE_ALIGN = 32 };

#define STICK_AXIS_FULL_SCALE 127.0F

unsigned char send_buffer[MAPLE_DEVICES * DEVICE_BYTES + MAPLE_ALIGN];
unsigned char receive_buffers[MAPLE_DEVICES][DEVICE_BYTES + MAPLE_ALIGN];

#define PORT_DEVICES(controller) controller, (controller) + 1, (controller) + 2
int device_map[MAPLE_DEVICES] = {
    PORT_DEVICES(CONTROLLER_A), PORT_DEVICES(CONTROLLER_B),
    PORT_DEVICES(CONTROLLER_C), PORT_DEVICES(CONTROLLER_D)};
void *device_buffers[MAPLE_DEVICES] = {
    receive_buffers[0], receive_buffers[1],  receive_buffers[2],
    receive_buffers[3], receive_buffers[4],  receive_buffers[5],
    receive_buffers[6], receive_buffers[7],  receive_buffers[8],
    receive_buffers[9], receive_buffers[10], receive_buffers[11]};

#ifndef JGR_SELECTOR
unsigned controller_devices[INPUT_PAD_COUNT] = {CONTROLLER_A, CONTROLLER_B,
                                                CONTROLLER_C, CONTROLLER_D};

void init_peripherals(void)
{
    pdInitPeripheralEx(MAPLE_ACTIVE_LOGIC, device_map, device_buffers,
                       send_buffer, MAPLE_DEVICES);
}

void update_peripherals(void)
{
    const Peripheral *pad;
    unsigned i;
    for (i = 0; i < INPUT_PAD_COUNT; ++i) {
        float length;

        pad = pdGetPeripheral(controller_devices[i]);
        buttons[i].held = pad->on;
#ifdef JGR_JP
        if (pad->on & PAD_C) {
            buttons[i].held |= PAD_R;
        }
        if (pad->on & PAD_Z) {
            buttons[i].held |= PAD_L;
        }
#endif
        buttons[i].pressed = pad->press;
        buttons[i].released = pad->release;
        sticks[i].x = pad->x1;
        sticks[i].y = pad->y1;
        sticks[i].angle = game_angle(sticks[i].x, -sticks[i].y);
        length = game_sqrt(pad->x1 * pad->x1 + pad->y1 * pad->y1) /
                 STICK_AXIS_FULL_SCALE;
        if (length > 1.0F) {
            length = 1.0F;
        }
        sticks[i].length = length;
        triggers[i].right = pad->r;
        triggers[i].left = pad->l;
    }
}
#endif
