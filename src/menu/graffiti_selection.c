#include "graffiti/graffiti_menu.h"
#include "input/input.h"
#include "editor/editor_menu.h"
#include "sound/playback.h"

void update_graffiti_menu(Task *task)
{
    check_graffiti_drive((GraffitiMenu *)task);
    switch (((GraffitiMenu *)task)->state) {
    case GRAFFITI_SCAN:
        count_graffiti_saves((GraffitiMenu *)task);
        break;
    case GRAFFITI_CHOOSE_SIZE:
        choose_graffiti_size((GraffitiMenu *)task);
        break;
    case GRAFFITI_CHOOSE_ENTRY:
        choose_graffiti_entry((GraffitiMenu *)task);
        break;
    }
}

void count_graffiti_saves(GraffitiMenu *menu)
{
    if (((GraffitiReader *)graffiti_reader)->done == 1) {
        GraffitiIds custom = graffiti_custom_count_ids;
        GraffitiIds saved = graffiti_save_count_ids;
        unsigned i, total = 0, count, other;
        /* a size's custom file and its saves share its GRAFFITI_VMU_SLOTS.
         * the DreamKey files, one count for every size, take the slots the
         * fullest size leaves */
        for (i = 0; i < GRAFFITI_SIZES; ++i) {
            int present =
                count_graffiti_entries(menu->drive, custom.by_size[i]);
            if (present != -1 && present != 0) {
                ++menu->custom_counts[i];
            }
            count = count_graffiti_entries(menu->drive, saved.by_size[i]);
            if (count >=
                (unsigned)GRAFFITI_VMU_SLOTS - menu->custom_counts[i]) {
                menu->save_counts[i] =
                    (unsigned)GRAFFITI_VMU_SLOTS - menu->custom_counts[i];
            } else {
                menu->save_counts[i] = count;
            }
            if ((unsigned)(menu->custom_counts[i] + menu->save_counts[i]) >
                total) {
                total = menu->custom_counts[i] + menu->save_counts[i];
            }
        }
        other = count_graffiti_entries(menu->drive, GRAFFITI_FILE_DREAMKEY);
        if (total + other > GRAFFITI_VMU_SLOTS) {
            menu->dreamkey_count = GRAFFITI_VMU_SLOTS - total;
        } else {
            menu->dreamkey_count = other;
        }
        menu->state = GRAFFITI_CHOOSE_SIZE;
    }
}

void choose_graffiti_size(GraffitiMenu *menu)
{
    if ((buttons[0].pressed & PAD_UP) || editor_stick_press(PAD_UP)) {
        if (menu->size != 0) {
            --menu->size;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    } else if ((buttons[0].pressed & PAD_DOWN) ||
               editor_stick_press(PAD_DOWN)) {
        if ((unsigned)menu->size < GRAFFITI_SIZES - 1) {
            ++menu->size;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
    }
    if (buttons[0].pressed & PAD_A) {
        menu->state = GRAFFITI_CHOOSE_ENTRY;
        PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
    } else if (buttons[0].pressed & PAD_B) {
        editor_set_menu_mode(EDITOR_MENU_START);
        delete_task(&menu->task);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    } else if (buttons[0].pressed & PAD_START) {
        editor_set_menu_mode(EDITOR_MENU_LEAVE);
        PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
    }
}
