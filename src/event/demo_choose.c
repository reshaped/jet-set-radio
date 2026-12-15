#include "save/settings.h"
#include "task/stage.h"
#include "task/demo.h"

int cleared_missions(void);
int count_fourth_missions(int mask);

/* the demo after the mission get_stage_id gives, or -1 for none. a fourth
 * mission's demo is 21, 22 or 23, as one, two or three fourth missions are
 * cleared. with none cleared, choose_demo never returns */
int choose_demo(void)
{
    int id = -1;
    int mission = get_stage_id();
    int route = game_settings.story_route;
    int mask = cleared_missions();

    switch (mission) {
    case PROGRESS_INTRO:
        id = 0;
        break;
    case PROGRESS_SHIBUYA_1:
        id = 1;
        break;
    case PROGRESS_SHIBUYA_2:
        if ((mask & (1 << PROGRESS_KOGANE_3)) &&
            (mask & (1 << PROGRESS_BENTEN_3))) {
            id = 3;
        } else {
            id = 2;
        }
        break;
    case PROGRESS_SHIBUYA_3:
        id = 20;
        break;
    case PROGRESS_SHIBUYA_4:
        switch (count_fourth_missions(mask)) {
        case 1:
            id = 21;
            break;
        case 2:
            id = 22;
            break;
        case 3:
            id = 23;
            break;
        default:
            for (;;) {
            }
        }
        break;
    case PROGRESS_KOGANE_1:
        if (route == STORY_BENTEN_FIRST) {
            id = 6;
        } else {
            id = 4;
        }
        break;
    case PROGRESS_KOGANE_2:
        if (route == STORY_BENTEN_FIRST) {
            id = 7;
        } else {
            id = 5;
        }
        break;
    case PROGRESS_KOGANE_3:
        if (route == STORY_BENTEN_FIRST) {
            if (mask & (1 << PROGRESS_BENTEN_3)) {
                id = 11;
            } else {
                id = 10;
            }
        } else {
            if (mask & (1 << PROGRESS_BENTEN_3)) {
                id = 9;
            } else {
                id = 8;
            }
        }
        break;
    case PROGRESS_KOGANE_4:
        switch (count_fourth_missions(mask)) {
        case 1:
            id = 21;
            break;
        case 2:
            id = 22;
            break;
        case 3:
            id = 23;
            break;
        default:
            for (;;) {
            }
        }
        break;
    case PROGRESS_BENTEN_1:
        if (route == STORY_KOGANE_FIRST) {
            id = 12;
        } else {
            id = 13;
        }
        break;
    case PROGRESS_BENTEN_2:
        if (route == STORY_KOGANE_FIRST) {
            id = 14;
        } else {
            id = 15;
        }
        break;
    case PROGRESS_BENTEN_3:
        if (route == STORY_KOGANE_FIRST) {
            if (mask & (1 << PROGRESS_KOGANE_3)) {
                id = 17;
            } else {
                id = 16;
            }
        } else {
            if (mask & (1 << PROGRESS_KOGANE_3)) {
                id = 19;
            } else {
                id = 18;
            }
        }
        break;
    case PROGRESS_BENTEN_4:
        switch (count_fourth_missions(mask)) {
        case 1:
            id = 21;
            break;
        case 2:
            id = 22;
            break;
        case 3:
            id = 23;
            break;
        default:
            for (;;) {
            }
        }
        break;
    case PROGRESS_BENTEN_5:
        id = 24;
        break;
    case PROGRESS_FINAL:
        id = 25;
        break;
    case PROGRESS_BANTAM:
        id = 32;
        break;
    case PROGRESS_GRIND_SQUARE:
        id = 33;
        break;
    case PROGRESS_COMBO_AND_CUBE:
        id = 31;
        break;
    }
    return id;
}

/* PROGRESS_FINAL's bit, the one after PROGRESS_BENTEN_5's, where
 * PROGRESS_PIRANHA's would fall. nothing reads it */
#define FINAL_MISSION_BIT 14

/* a mask of the missions cleared. bit n stands for mission n, from
 * PROGRESS_INTRO to PROGRESS_BENTEN_5, and FINAL_MISSION_BIT for
 * PROGRESS_FINAL */
int cleared_missions(void)
{
    int mask = 0;
    if (game_settings.progress[PROGRESS_INTRO]) {
        mask |= 1 << PROGRESS_INTRO;
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_1]) {
        mask |= 1 << PROGRESS_SHIBUYA_1;
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_2]) {
        mask |= 1 << PROGRESS_SHIBUYA_2;
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_3]) {
        mask |= 1 << PROGRESS_SHIBUYA_3;
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_4]) {
        mask |= 1 << PROGRESS_SHIBUYA_4;
    }
    if (game_settings.progress[PROGRESS_KOGANE_1]) {
        mask |= 1 << PROGRESS_KOGANE_1;
    }
    if (game_settings.progress[PROGRESS_KOGANE_2]) {
        mask |= 1 << PROGRESS_KOGANE_2;
    }
    if (game_settings.progress[PROGRESS_KOGANE_3]) {
        mask |= 1 << PROGRESS_KOGANE_3;
    }
    if (game_settings.progress[PROGRESS_KOGANE_4]) {
        mask |= 1 << PROGRESS_KOGANE_4;
    }
    if (game_settings.progress[PROGRESS_BENTEN_1]) {
        mask |= 1 << PROGRESS_BENTEN_1;
    }
    if (game_settings.progress[PROGRESS_BENTEN_2]) {
        mask |= 1 << PROGRESS_BENTEN_2;
    }
    if (game_settings.progress[PROGRESS_BENTEN_3]) {
        mask |= 1 << PROGRESS_BENTEN_3;
    }
    if (game_settings.progress[PROGRESS_BENTEN_4]) {
        mask |= 1 << PROGRESS_BENTEN_4;
    }
    if (game_settings.progress[PROGRESS_BENTEN_5]) {
        mask |= 1 << PROGRESS_BENTEN_5;
    }
    if (game_settings.progress[PROGRESS_FINAL]) {
        mask |= 1 << FINAL_MISSION_BIT;
    }
    return mask;
}

int count_fourth_missions(int mask)
{
    int count = 0;
    if (mask & (1 << PROGRESS_SHIBUYA_4)) {
        ++count;
    }
    if (mask & (1 << PROGRESS_KOGANE_4)) {
        ++count;
    }
    if (mask & (1 << PROGRESS_BENTEN_4)) {
        ++count;
    }
    return count;
}
