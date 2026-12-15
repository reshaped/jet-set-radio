#include "system/display.h"
#include "selector.h"

int selector_frame(void)
{
    if (update_selector()) {
        njWaitVSync();
        njWaitVSync();
        njStopDisplay();
        return -1;
    }
    draw_selector();
    return 0;
}
