#include "timing.h"
#include "input/input.h"
#include "editor/editor2d.h"
#include "editor/editor3d.h"
#include "editor/editor_menu.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "menu/garage_menu.h"

static FadeTask *editor_fade;

/* menu->hold[index] counts the ticks button is held. each time it passes half
 * a second, it falls back a tenth. at 30 ticks a second, it reaches half a
 * second at tick 15 and every 3 ticks after. at 25, it steps from 12 past 12.5
 * to 13, and falls back to 10.5. it reaches 12.5 again at tick 15, and every 5
 * ticks after */
#define UPDATE_HOLD(button, index)                                             \
    do {                                                                       \
        if (buttons[0].held & (button)) {                                      \
            menu->hold[index] += 1.0F;                                         \
            if (menu->hold[index] > GAME_TICKS_PER_SECOND * 0.5F)              \
                menu->hold[index] -= GAME_TICKS_PER_SECOND * 0.1F;             \
        } else {                                                               \
            menu->hold[index] = 0.0F;                                          \
        }                                                                      \
    } while (0)

/* common subexpression elimination is off for update_editor_menu, the file's
 * one function */
#pragma opt_common_subs off
void update_editor_menu(Task *task)
{
    Editor3D *letters = (Editor3D *)find_task(TASK_EDITOR_CANVAS);
    Editor2D *brush = (Editor2D *)find_task(TASK_EDITOR_BRUSH);
    Task *prompt = find_task(TASK_EDITOR_SAVE);
    Task *files = find_task(TASK_GRAFFITI_MENU);
    EditorMenu *menu = (EditorMenu *)task;

    UPDATE_HOLD(PAD_LEFT, 0);
    UPDATE_HOLD(PAD_RIGHT, 1);
    UPDATE_HOLD(PAD_UP, 2);
    UPDATE_HOLD(PAD_DOWN, 3);
    menu->last_x = menu->stick_x;
    menu->last_y = menu->stick_y;
    menu->stick_x = sticks[0].x;
    menu->stick_y = sticks[0].y;

    switch (menu->phase) {
    case EDITOR_START_FADE:
        if (letters) {
            letters->enabled = 1;
        }
        editor_fade = (FadeTask *)create_fade_task(task);
        begin_fade(editor_fade, 0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        menu->phase = EDITOR_FADE_IN;
        break;
    case EDITOR_FADE_IN:
        if (!get_fade_state(editor_fade)) {
            menu->phase = EDITOR_ACTIVE;
            delete_task_reparent_child(&editor_fade->task);
        }
        break;
    case EDITOR_ACTIVE:
        switch (menu->mode) {
        case EDITOR_MENU_LEAVE:
            editor_fade = (FadeTask *)create_fade_task(task);
            begin_fade(editor_fade, 0xff000000,
                       (SCREEN_FADE_STEP * MOTION_STEP));
            menu->phase = EDITOR_FADE_OUT;
            break;
        }
        break;
    case EDITOR_FADE_OUT:
        if (!get_fade_state(editor_fade)) {
            menu->phase = EDITOR_LEAVE;
        }
        break;
    case EDITOR_LEAVE:
        set_garage_selection(GARAGE_LEAVE);
        break;
    }

    switch (menu->mode) {
    case EDITOR_MENU_START:
        editor_choose_mode(menu);
        menu->draw = editor_draw_modes;
        break;
    case EDITOR_MENU_FILES:
        if (!files) {
            create_graffiti_menu(task);
        }
        menu->draw = 0;
        break;
    case EDITOR_MENU_SIZE:
        if (letters) {
            delete_task(&letters->task);
        }
        if (brush) {
            delete_task(&brush->task);
        }
        editor_choose_size(menu);
        menu->draw = editor_draw_sizes;
        break;
    case EDITOR_MENU_LETTERS:
        if (letters && brush && !letters->enabled) {
            if (brush->enabled) {
                brush->enabled = 0;
                editor_reset_key_cursor();
            }
            letters->enabled = 1;
        }
        menu->draw = 0;
        break;
    case EDITOR_MENU_SAVE_LETTERS:
        if (letters && !prompt) {
            letters->enabled = 0;
            create_editor_save(task);
        }
        menu->draw = 0;
        break;
    case EDITOR_MENU_BRUSH:
        if (letters && brush && !brush->enabled) {
            if (letters->enabled) {
                letters->enabled = 0;
                reset_brush_mode();
            }
            brush->enabled = 1;
        }
        menu->draw = 0;
        break;
    case EDITOR_MENU_SAVE_BRUSH:
        if (brush && !prompt) {
            brush->enabled = 0;
            create_editor_save(task);
        }
        menu->draw = 0;
        break;
    }

    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}
