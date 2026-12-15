#include "player/skater.h"
#include "menu/garage_menu.h"
#include "graffiti/graffiti.h"
#include "save/settings.h"
#include "task/transition.h"
#include "system/member_offset.h"

#if defined(JGR_JP) && !defined(NONMATCHING)
extern signed char skip_network_settings;
int ntInfInit(void *info, void *work);
int ntInfGetLoginId(int slot, char *out);
#endif

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void reset_game_progress(int mode)
{
    int i, j;

#ifdef JGR_SETTINGS_TEXTURE
    init_settings_texture();
    read_settings_texture();
    game_settings.signature = SETTINGS_SIGNATURE;
#endif
    clear_texture_flags(TEXTURE_ALL);
    for (i = 0; i < (long)GARAGE_SKATERS; i++) {
        game_settings.characters[i] = SKATER_LOCKED;
    }
    game_settings.characters[SKATER_BEAT] = SKATER_AVAILABLE;
    {
        unsigned long offset = MEMBER_OFFSET(GameSettings, completion);
        unsigned char *out =
            (unsigned char *)(offset + (unsigned long)&game_settings);
        for (i = 0; i < DISTRICTS; i++) {
            out[i] = 0;
        }
    }
    for (i = 0; i < PROGRESS_SLOTS; i++) {
        game_settings.progress[i] = MISSION_UNCLEARED;
    }
    game_settings.story_route = STORY_NO_ROUTE;
    {
        unsigned long offset = MEMBER_OFFSET(GameSettings, selected_graffiti);
        typedef signed char Selection[3];
        Selection *selection;
        Selection *out = (Selection *)(offset + (unsigned long)&game_settings);
        for (i = 0; i < 3; i++) {
            (*(selection = out))[i] = 0;
        }
    }
    /* @bug the loop clears 90 of the 102 graffiti flags, which number
     * 3 * GRAFFITI_PER_SIZE. without JGR_SETTINGS_TEXTURE to zero them first,
     * the last 12 keep their values */
    for (i = 0; i < 90L; i++) {
        set_graffiti_flag(i, 0);
    }
    set_graffiti_flag(0, 1);
    set_graffiti_flag(GRAFFITI_PER_SIZE, 1);
    set_graffiti_flag(2 * GRAFFITI_PER_SIZE, 1);

    game_settings.story_clear_count = 0;
    for (i = 0; i < RECORD_PAGES; i++) {
        j = 0;
        if (j < (long)RECORDS_PER_PAGE) {
            do {
                game_settings.records[i][j].score = 0;
                game_settings.records[i][j].rank = 0;
                game_settings.records[i][j].skater = 0;
                game_settings.records[i][j].stage = 0;
            } while (++j < (long)RECORDS_PER_PAGE);
        }
    }
    garage_notice_seen[STORY_NOTICE_START] = 0;
    garage_notice_seen[STORY_NOTICE_SHIBUYA_3] = 0;
    garage_notice_seen[STORY_NOTICE_GRIND_SQUARE] = 0;
#if defined(JGR_JP) && !defined(NONMATCHING)
    if (!skip_network_settings && !ntInfInit(0, 0)) {
        ntInfGetLoginId(1, (char *)game_settings.network_data);
    }
#endif
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
}
