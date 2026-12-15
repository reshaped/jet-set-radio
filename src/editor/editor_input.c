#include "timing.h"
#include "input/input.h"
#include "draw/rectangle.h"
#include "editor/editor_menu.h"
#include "editor/editor_draw_common.h"

void editor_set_menu_mode(int mode)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);

    if (menu) {
        menu->mode = mode;
    }
}

/* whether direction repeats this tick. update_editor_menu's hold count paces
 * a held direction's repeats. at 30 ticks a second, they start at half a
 * second and come every tenth after. at 25, they start at tick 15 and come
 * every 5 ticks */
int editor_direction_repeats(unsigned direction)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    int held = 0;

    if (menu) {
        switch (direction) {
        case PAD_LEFT:
            if (menu->hold[0] >= (GAME_TICKS_PER_SECOND * 0.5F)) {
                held = 1;
            }
            break;
        case PAD_RIGHT:
            if (menu->hold[1] >= (GAME_TICKS_PER_SECOND * 0.5F)) {
                held = 1;
            }
            break;
        case PAD_UP:
            if (menu->hold[2] >= (GAME_TICKS_PER_SECOND * 0.5F)) {
                held = 1;
            }
            break;
        case PAD_DOWN:
            if (menu->hold[3] >= (GAME_TICKS_PER_SECOND * 0.5F)) {
                held = 1;
            }
            break;
        }
    }
    return held;
}

unsigned editor_stick_press(unsigned mask)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    unsigned pressed = 0;
    float threshold = 63.5F;

    if (menu) {
        if ((mask & PAD_RIGHT) && menu->last_x < threshold &&
            menu->stick_x >= threshold) {
            pressed |= PAD_RIGHT;
        }
        if ((mask & PAD_LEFT) && menu->last_x > -threshold &&
            menu->stick_x <= -threshold) {
            pressed |= PAD_LEFT;
        }
        if ((mask & PAD_DOWN) && menu->last_y < threshold &&
            menu->stick_y >= threshold) {
            pressed |= PAD_DOWN;
        }
        if ((mask & PAD_UP) && menu->last_y > -threshold &&
            menu->stick_y <= -threshold) {
            pressed |= PAD_UP;
        }
    }
    return pressed;
}

void editor_latch_x_start(void)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);

    if (menu && !menu->size && (buttons[0].held & PAD_X) &&
        (buttons[0].pressed & PAD_START)) {
        menu->x_start = 1;
    }
}

void editor_draw_x_start(void)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);

    if (menu && menu->x_start) {
        draw_rectangle(272, 152, 368, 232, 1, OUTLINE_COLOR, 0);
    }
}
