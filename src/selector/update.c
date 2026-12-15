#include "selector.h"

int update_selector(void)
{
    if (selector_exit_requested()) {
        selector_finished = 1;
        return 1;
    }
    return selector_steps[selector_state]();
}
