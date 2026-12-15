#include "timing.h"
#include "runtime.h"
#include "motion/angles.h"
#include "menu/records_menu.h"
#include "sound/playback.h"
#include "input/input.h"

/* the last tick's stick tells a new push from a held one. a push counts
 * only if the stick was centered, or pushed the other way, on the tick
 * before */
static int previous_angle;
static float previous_length;

void init_records_menu(Task *task)
{
    RecordsMenu *menu = (RecordsMenu *)task;
    menu->state = RECORDS_START;
    menu->selection = 0;
    menu->scale = 1;
    menu->position.x = 0;
    menu->position.y = 0;
    menu->position.z = -44;
    menu->frame = 0;
    menu->scroll = 0;
    menu->target = 0;
    menu->step = MOTION_STEP;
}

void update_records_menu(Task *task)
{
    RecordsMenu *menu = (RecordsMenu *)task;
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    int row;

    switch (menu->state) {
    case RECORDS_START:
        menu->state = RECORDS_INTRO;
        break;
    case RECORDS_SELECT:
        row = menu->selection >> 2;
        if (buttons[0].pressed & PAD_B) {
            menu->state = RECORDS_EXIT;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if ((!(njCos(previous_angle) > -0.5F && previous_length > 0) &&
                    njCos(angle) > 0.5F && fabs(njSin(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_UP)) {
            menu->step = MOTION_STEP;
            if (--menu->selection < 0) {
                if (ALL_RECORDS) {
                    menu->selection = RECORD_PAGES - 1;
                    menu->step = 2 * MOTION_STEP;
                } else {
                    menu->selection = TOKYO_RECORD_PAGES - 1;
                }
            } else {
                menu->step = MOTION_STEP;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if ((!(njCos(previous_angle) < 0.5F && previous_length > 0) &&
                    njCos(angle) < -0.5F && fabs(njSin(angle)) < 0.5F &&
                    length > 0) ||
                   (buttons[0].pressed & PAD_DOWN)) {
            menu->step = MOTION_STEP;
            if (ALL_RECORDS) {
                if (++menu->selection == RECORD_PAGES) {
                    menu->selection = 0;
                    menu->step = 2 * MOTION_STEP;
                }
            } else if (++menu->selection == TOKYO_RECORD_PAGES) {
                menu->selection = 0;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        if (ALL_RECORDS && row != menu->selection >> 2) {
            menu->target = result_scroll_positions[menu->selection >> 2];
            if (menu->target < menu->scroll) {
                menu->state = RECORDS_UP;
            } else if (menu->target > menu->scroll) {
                menu->state = RECORDS_DOWN;
            }
        }
        break;
    case RECORDS_UP:
        menu->scroll -= menu->step;
        if (menu->scroll <= menu->target) {
            menu->scroll = menu->target;
            menu->state = RECORDS_SELECT;
        }
        break;
    case RECORDS_DOWN:
        menu->scroll += menu->step;
        if (menu->scroll >= menu->target) {
            menu->scroll = menu->target;
            menu->state = RECORDS_SELECT;
        }
        break;
    case RECORDS_EXIT:
        delete_task(task);
        break;
    case RECORDS_INTRO:
        break;
    }
    previous_angle = angle;
    previous_length = length;
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}
