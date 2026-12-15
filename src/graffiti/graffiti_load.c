#include "archives/buffers.h"
#include "graffiti/graffiti_menu.h"
#include "textures/texture.h"
#include "save/settings.h"
#ifdef NONMATCHING
#include "save/backup.h"
#endif

void load_graffiti_entry(GraffitiMenu *menu)
{
    unsigned selected = menu->selected[menu->size];
    if (selected < GRAFFITI_PER_SIZE) {
        GraffitiIds groups = graffiti_texture_groups;
        start_texture_transition(groups.by_size[menu->size], selected);
        menu->labels[0][0] = 0;
        menu->labels[1][0] = 0;
        menu->labels[2][0] = 0;
        menu->load_done = 0;
        return;
    } else {
        GraffitiIds custom = graffiti_custom_load_ids;
        GraffitiIds saved = graffiti_save_load_ids;
        int drive = 0, type, index = 0;

        if (selected < GRAFFITI_PER_SIZE + menu->custom_counts[menu->size]) {
            type = custom.by_size[menu->size];
        } else if (selected < GRAFFITI_PER_SIZE +
                                  menu->custom_counts[menu->size] +
                                  menu->save_counts[menu->size]) {
            type = saved.by_size[menu->size];
            index =
                selected - GRAFFITI_PER_SIZE - menu->custom_counts[menu->size];
        } else if (selected <
                   GRAFFITI_PER_SIZE + menu->custom_counts[menu->size] +
                       menu->save_counts[menu->size] + menu->dreamkey_count) {
            type = GRAFFITI_FILE_DREAMKEY;
            index = selected - GRAFFITI_PER_SIZE -
                    menu->custom_counts[menu->size] -
                    menu->save_counts[menu->size];
#ifdef NONMATCHING
        } else {
            return;
#endif
        }
#ifdef NONMATCHING
        {
            int blocks = select_graffiti_entry(drive, type, index);
            if (blocks < 2 ||
                (unsigned)blocks > sizeof(save_work.image) / VMU_BLOCK ||
                !read_graffiti_entry(drive, type, index, demo_buffer)) {
                menu->load_failed = 1;
                menu->load_done = 1;
                return;
            }
        }
#else
        select_graffiti_entry(drive, type, index);
        read_graffiti_entry(drive, type, index, demo_buffer);
#endif
    }
    menu->labels[0][0] = 0;
    menu->labels[1][0] = 0;
    menu->labels[2][0] = 0;
    menu->load_done = 0;
}
