#pragma opt_common_subs off
#include "draw/ninja_state.h"
#include "menu/retry_menu.h"
#include "system/byte.h"
#include "motion/model_depth.h"

void draw_retry_menu(RetryMenu *menu)
{
    ScreenBounds bounds;

    njControl3D(0);
    ++menu->timer;
    switch (menu->state) {
    case RETRY_CHOOSE:
    case RETRY_FADE_OUT:
        draw_retry_title(menu->timer, menu->mode);
        if (menu->selectable) {
            draw_retry_choice(menu->timer, menu->choice);
        }
        break;
    }
    /* shade the whole screen black, as opaque as menu->alpha */
    bounds.top = 0;
    bounds.left = 0;
    bounds.bottom = 480;
    bounds.right = 640;
    draw_screen_bounds(&bounds, -1.25F, (unsigned)load_u8(&menu->alpha) << 24);
}
