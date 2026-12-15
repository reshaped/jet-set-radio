/* hold_pulse counts ticks down by one a call and starts the shrink at 0.
 * the port holds a pulse at -1, where ENEMY_BOMBER_ALT's members start
 * theirs. it also shrinks a pulse at 0 on its first tick */
#include "effect/pulse.h"
#include <assert.h>

int main(void)
{
    Pulse pulse = {0};
    pulse.state = PULSE_HOLD;
    pulse.ticks = -1;
    for (int tick = 0; tick < 100; ++tick) {
        hold_pulse(&pulse.task);
    }
    assert(pulse.state == PULSE_HOLD && pulse.ticks == -1);

    pulse.ticks = 2;
    hold_pulse(&pulse.task);
    assert(pulse.state == PULSE_HOLD && pulse.ticks == 1);
    hold_pulse(&pulse.task);
    assert(pulse.state == PULSE_SHRINK && pulse.ticks == 0);

    pulse.state = PULSE_HOLD;
    pulse.ticks = 0;
    hold_pulse(&pulse.task);
    assert(pulse.state == PULSE_SHRINK);
    return 0;
}
