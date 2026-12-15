#include "save/settings.h"
#include "player/skater.h"
#include "task/stage.h"
#include "menu/results.h"

int result_character(void)
{
    int event = stage_primary_id();
    unsigned stage = get_stage_id();

    switch (stage) {
    case PROGRESS_INTRO:
        if (event == RECRUIT_GUM) {
            return SKATER_GUM;
        }
        if (event == RECRUIT_TAB) {
            return SKATER_TAB;
        }
        return -1;
    case PROGRESS_PIRANHA:
        if (event == RECRUIT_PIRANHA) {
            return SKATER_PIRANHA;
        }
        return -1;
    case PROGRESS_COMBO_AND_CUBE:
        if (event == RECRUIT_COMBO_AND_CUBE) {
            return SKATER_COMBO;
        }
        return SKATER_CUBE;
    case PROGRESS_GARAM:
        if (event == RECRUIT_GARAM) {
            return SKATER_GARAM;
        }
        return -1;
    case PROGRESS_POTS:
        if (event == RECRUIT_POTS) {
            return SKATER_POTS;
        }
        return -1;
    case PROGRESS_SLATE:
        return SKATER_SLATE;
    case PROGRESS_MEW:
        if (event == RECRUIT_MEW) {
            return SKATER_MEW;
        }
        return -1;
    case PROGRESS_YOYO:
        return SKATER_YOYO;
    }
    return -1;
}
