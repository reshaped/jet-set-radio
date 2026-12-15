/* a confirmed design takes effect once its texture transition or card read
 * finishes. the settings then record a built-in design's cell, and 0 for a
 * design from the card */
#include "sound/music.h"
#include "graffiti/graffiti_menu.h"
#include "editor/editor_menu.h"
#include "input/input.h"
#include "vmu/lcd.h"
#include "save/settings.h"
#include "sound/playback.h"

/* a trigger steps the tolerance once. both triggers must fall below
 * GRAFFITI_TRIGGER_THRESHOLD before either steps it again */
int graffiti_triggers_released;
enum { GRAFFITI_TRIGGER_THRESHOLD = 128, GRAFFITI_LOAD_SOUND = 10 };

#define MOVE(direction)                                                        \
    ((buttons[0].pressed & (direction)) ||                                     \
     editor_direction_repeats(direction) || editor_stick_press(direction))
#define SELECTED menu->selected[menu->size]
#define TOTAL_ENTRIES                                                          \
    (GRAFFITI_PER_SIZE + menu->custom_counts[menu->size] +                     \
     menu->save_counts[menu->size] + menu->dreamkey_count)

#pragma opt_common_subs off
void choose_graffiti_entry(GraffitiMenu *menu)
{
    GraffitiIds masks = graffiti_texture_masks;

    if (menu->load_failed) {
        if (buttons[0].pressed & PAD_A || buttons[0].pressed & PAD_B) {
            set_lcd_mode(LCD_DEFAULT);
            menu->load_failed = 0;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        return;
    }

    if (!menu->load_done) {
        unsigned offset = menu->size * sizeof(int);
        unsigned selected = *(int *)((char *)menu->selected + offset);
        int count = *(int *)((char *)menu->builtin_counts + offset);
        if (selected < count) {
            int size;
            if (find_task(TASK_TEXTURE_TRANSITION)) {
                return;
            }
            release_demo_textures(masks.by_size[menu->size]);
            prepare_transition(masks.by_size[menu->size]);
#ifdef JGR_SETTINGS_TEXTURE
            read_settings_texture();
#endif
            size = menu->size;
            game_settings.selected_graffiti[size] = menu->selected[size];
#ifdef JGR_SETTINGS_TEXTURE
            write_settings_texture();
#endif
            menu->load_done = 1;
        } else if (((GraffitiReader *)graffiti_reader)->done == 1) {
#ifdef NONMATCHING
            if (graffiti_reader_failed() || !refresh_graffiti_entry(menu)) {
                menu->load_failed = 1;
                menu->load_done = 1;
                return;
            }
#else
            if (!refresh_graffiti_entry(menu)) {
                menu->load_failed = 1;
                menu->load_done = 1;
                return;
            }
#endif
            release_demo_textures(masks.by_size[menu->size]);
            set_texture_flags(masks.by_size[menu->size]);
            prepare_transition(masks.by_size[menu->size]);
#ifdef JGR_SETTINGS_TEXTURE
            read_settings_texture();
#endif
            game_settings.selected_graffiti[menu->size] = 0;
#ifdef JGR_SETTINGS_TEXTURE
            write_settings_texture();
#endif
            menu->load_done = 1;
#if defined(JGR_EU) || defined(JGR_JP)
            select_graffiti_music();
#endif
        } else {
            return;
        }
    }

    if (MOVE(PAD_LEFT)) {
        int size = menu->size;
        if (menu->selected[size] != 0) {
            --menu->selected[size];
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (MOVE(PAD_RIGHT)) {
        int size = menu->size;
        if ((unsigned)menu->selected[size] < TOTAL_ENTRIES - 1) {
            ++menu->selected[size];
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (MOVE(PAD_UP)) {
        int size = menu->size;
        if ((unsigned)menu->selected[size] >= GRAFFITI_COLUMNS) {
            menu->selected[size] -= GRAFFITI_COLUMNS;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (MOVE(PAD_DOWN)) {
        int size = menu->size;
        if ((unsigned)menu->selected[size] < TOTAL_ENTRIES - GRAFFITI_COLUMNS) {
            menu->selected[size] += GRAFFITI_COLUMNS;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if (buttons[0].pressed & PAD_A) {
        unsigned selected = menu->selected[menu->size];
        if (selected < GRAFFITI_PER_SIZE) {
            /* the size's first unlock flag, menu->size * GRAFFITI_PER_SIZE,
             * spelled in shifts as the original's code computes it */
            if (game_settings
                    .graffiti[(((menu->size << 4) + (unsigned)menu->size)
                               << 1) +
                              selected] == 1) {
                load_graffiti_entry(menu);
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
                menu->confirmed_selection[menu->size] = SELECTED;
            }
        } else if ((unsigned)SELECTED < TOTAL_ENTRIES) {
            PLAY_MENU_SOUND(GRAFFITI_LOAD_SOUND);
            stop_graffiti_music();
            load_graffiti_entry(menu);
#ifdef NONMATCHING
            if (!menu->load_failed) {
                menu->confirmed_selection[menu->size] = SELECTED;
            }
#else
            menu->confirmed_selection[menu->size] = SELECTED;
#endif
        } else {
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        }
    } else if (buttons[0].pressed & PAD_B) {
        menu->state = GRAFFITI_CHOOSE_SIZE;
        select_graffiti_music();
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    } else if (buttons[0].pressed & PAD_START) {
        editor_set_menu_mode(EDITOR_MENU_LEAVE);
        select_graffiti_music();
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    } else if (triggers[0].right > GRAFFITI_TRIGGER_THRESHOLD) {
        if (graffiti_tolerance < GRAFFITI_TOLERANCE_MAX &&
            graffiti_triggers_released) {
            graffiti_tolerance += GRAFFITI_TOLERANCE_STEP;
            graffiti_triggers_released = 0;
        }
    } else if (triggers[0].left > GRAFFITI_TRIGGER_THRESHOLD) {
        if (graffiti_tolerance >= GRAFFITI_TOLERANCE_STEP &&
            graffiti_triggers_released) {
            graffiti_tolerance -= GRAFFITI_TOLERANCE_STEP;
            graffiti_triggers_released = 0;
        }
    }
    if (triggers[0].right < GRAFFITI_TRIGGER_THRESHOLD &&
        triggers[0].left < GRAFFITI_TRIGGER_THRESHOLD) {
        graffiti_triggers_released = 1;
    }
    if (!graffiti_tolerance) {
        graffiti_drop_background = 0;
    } else {
        graffiti_drop_background = 1;
    }
}
