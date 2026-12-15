#include <assert.h>
#include <math.h>
#include <string.h>
#include "input/input.h"
#include "input/peripheral.h"

extern unsigned char send_buffer[MAPLE_DEVICES * 2048 + 32];
extern unsigned char receive_buffers[MAPLE_DEVICES][2048 + 32];

static Peripheral pads[INPUT_PAD_COUNT];
static int initialized, reads;

void pdInitPeripheralEx(int logic, int *map, void **recv, void *send, int count)
{
    int i;
    assert(!logic && count == MAPLE_DEVICES && send == send_buffer);
    for (i = 0; i < count; ++i) {
        assert(map[i] ==
               i / MAPLE_DEVICES_PER_PORT * 6 + i % MAPLE_DEVICES_PER_PORT);
        assert(recv[i] == receive_buffers[i]);
    }
    ++initialized;
}

const Peripheral *pdGetPeripheral(unsigned port)
{
    assert(initialized == 1 && port == (reads % INPUT_PAD_COUNT) * 6U);
    ++reads;
    return &pads[port / 6];
}

int game_angle(float x, float y)
{
    const Peripheral *pad = &pads[(reads - 1) % INPUT_PAD_COUNT];
    assert(x == pad->x1 && y == -pad->y1);
    return x || y ? reads : STICK_NEUTRAL_ANGLE;
}

float game_sqrt(float value)
{
    return sqrtf(value);
}

int main(void)
{
    int i;
    init_peripherals();
    for (i = 0; i < INPUT_PAD_COUNT; ++i) {
        pads[i].on = 1U << i;
        pads[i].press = 2U << i;
        pads[i].release = 4U << i;
        pads[i].r = 255 - i;
        pads[i].l = 128 + i;
        pads[i].x1 = -30 * (i + 1);
        pads[i].y1 = i == 3 ? -120 : 40 * (i + 1);
    }
    pads[1].on |= PAD_Z;
    update_peripherals();
    assert(reads == INPUT_PAD_COUNT && PORT_A_ACTIVE());
    for (i = 0; i < INPUT_PAD_COUNT; ++i) {
        unsigned held = pads[i].on;
#ifdef JGR_JP
        /* the Japanese release also holds PAD_R for any pad holding PAD_C,
         * and PAD_L for any holding PAD_Z. here pad 0's bit is PAD_C, and pad
         * 1 holds PAD_Z */
        if (i == 0) {
            held |= PAD_R;
        } else if (i == 1) {
            held |= PAD_L;
        }
#endif
        assert(buttons[i].held == held && buttons[i].pressed == pads[i].press);
        assert(buttons[i].released == pads[i].release);
        assert(triggers[i].right == pads[i].r && triggers[i].left == pads[i].l);
        assert(sticks[i].x == pads[i].x1 && sticks[i].y == pads[i].y1);
        assert(sticks[i].angle == i + 1);
        assert(sticks[i].length == (i < 2 ? 50.0F * (i + 1) / 127.0F : 1.0F));
    }
    memset(pads, 0, sizeof(pads));
    update_peripherals();
    assert(reads == 2 * INPUT_PAD_COUNT && !PORT_A_ACTIVE());
    return 0;
}
