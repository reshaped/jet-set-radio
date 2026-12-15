#include "player/skater.h"
#include "menu/stage_map.h"
#include "task/scene.h"
#include "save/settings.h"
#include "menu/garage_menu.h"
#include "system/member_offset.h"

#ifdef __MWERKS__
#pragma optimize_for_size off
#endif

#define READ_BYTE(value) ((unsigned char)*(const signed char *)&(value))
#define PROGRESS(index) READ_BYTE(game_settings.progress[index])
#define UNLOCK(group, index)                                                   \
    ((unsigned char)(progress_offset +                                         \
                     (signed char                                              \
                          *)&game_settings)[map_unlocks[group][index]])

void init_stage_map_task(Task *task)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    GarageMenu *garage = (GarageMenu *)find_task(TASK_GARAGE);
    StageMap *map = (StageMap *)task;
    int i;
    unsigned shibuya_1_offset, progress_offset;

    map->state = MAP_START;
    map->stage_group = scene->selection.stage_group;
    map->stage_index = scene->selection.stage_index;
    for (i = 0; i < MAP_MARKERS; ++i) {
        map->marker_states[i] = MARKER_HIDDEN;
        map->frames[i] = 0;
    }

    /* a story marker opens once the missions before it are cleared. a cleared
     * mission's marker stays MARKER_HIDDEN */
    if ((unsigned char)((signed char *)&game_settings)[(
            shibuya_1_offset =
                MEMBER_OFFSET(GameSettings, progress[PROGRESS_SHIBUYA_1]))] !=
        MISSION_CLEARED) {
        map->marker_states[MARKER_SHIBUYA_1] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_SHIBUYA_1) == MISSION_CLEARED) {
        if (PROGRESS(PROGRESS_SHIBUYA_2) != MISSION_CLEARED) {
            map->marker_states[MARKER_SHIBUYA_2] = MARKER_OPEN;
        }
        if (PROGRESS(PROGRESS_KOGANE_1) != MISSION_CLEARED) {
            map->marker_states[MARKER_KOGANE_1] = MARKER_OPEN;
        }
        if (PROGRESS(PROGRESS_BENTEN_1) != MISSION_CLEARED) {
            map->marker_states[MARKER_BENTEN_1] = MARKER_OPEN;
        }
    }
    if (PROGRESS(PROGRESS_SHIBUYA_2) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_KOGANE_3) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_BENTEN_3) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_SHIBUYA_3) != MISSION_CLEARED) {
        map->marker_states[MARKER_SHIBUYA_3] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_KOGANE_1) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_KOGANE_2) != MISSION_CLEARED) {
        map->marker_states[MARKER_KOGANE_2] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_KOGANE_2) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_KOGANE_3) != MISSION_CLEARED) {
        map->marker_states[MARKER_KOGANE_3] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_BENTEN_1) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_BENTEN_2) != MISSION_CLEARED) {
        map->marker_states[MARKER_BENTEN_2] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_BENTEN_2) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_BENTEN_3) != MISSION_CLEARED) {
        map->marker_states[MARKER_BENTEN_3] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_GRIND_SQUARE) == MISSION_CLEARED) {
        if (PROGRESS(PROGRESS_SHIBUYA_4) != MISSION_CLEARED) {
            map->marker_states[MARKER_SHIBUYA_4] = MARKER_OPEN;
        }
        if (PROGRESS(PROGRESS_KOGANE_4) != MISSION_CLEARED) {
            map->marker_states[MARKER_KOGANE_4] = MARKER_OPEN;
        }
        if (PROGRESS(PROGRESS_BENTEN_4) != MISSION_CLEARED) {
            map->marker_states[MARKER_BENTEN_4] = MARKER_OPEN;
        }
    }
    if (PROGRESS(PROGRESS_SHIBUYA_4) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_KOGANE_4) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_BENTEN_4) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_BENTEN_5) != MISSION_CLEARED) {
        map->marker_states[MARKER_BENTEN_5] = MARKER_OPEN;
    }
    if (PROGRESS(PROGRESS_BENTEN_5) == MISSION_CLEARED &&
        PROGRESS(PROGRESS_FINAL) != MISSION_CLEARED) {
        map->marker_states[MARKER_FINAL] = MARKER_OPEN;
    }

    /* a district's Jet Graffiti and Jet Technique open once their map_unlocks
     * missions are cleared. a story clear opens them all */
    progress_offset = MEMBER_OFFSET(GameSettings, progress);
    if (UNLOCK(DISTRICT_SHIBUYA, UNLOCK_GRAFFITI) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_SHIBUYA_GRAFFITI] = MARKER_OPEN;
    }
    if (UNLOCK(DISTRICT_KOGANE, UNLOCK_GRAFFITI) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_KOGANE_GRAFFITI] = MARKER_OPEN;
    }
    if (UNLOCK(DISTRICT_BENTEN, UNLOCK_GRAFFITI) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_BENTEN_GRAFFITI] = MARKER_OPEN;
    }
    if (UNLOCK(DISTRICT_SHIBUYA, UNLOCK_TECHNIQUE) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_SHIBUYA_TECHNIQUE] = MARKER_OPEN;
    }
    if (UNLOCK(DISTRICT_KOGANE, UNLOCK_TECHNIQUE) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_KOGANE_TECHNIQUE] = MARKER_OPEN;
    }
    if (UNLOCK(DISTRICT_BENTEN, UNLOCK_TECHNIQUE) == MISSION_CLEARED ||
        game_settings.story_clear_count) {
        map->marker_states[MARKER_BENTEN_TECHNIQUE] = MARKER_OPEN;
    }
    if (READ_BYTE(game_settings.characters[SKATER_PIRANHA]) ==
        SKATER_AVAILABLE) {
        map->marker_states[MARKER_SHIBUYA_CRUSH] = MARKER_OPEN;
    }
    if (READ_BYTE(game_settings.characters[SKATER_SLATE]) == SKATER_AVAILABLE) {
        map->marker_states[MARKER_KOGANE_CRUSH] = MARKER_OPEN;
    }
    if (READ_BYTE(game_settings.characters[SKATER_YOYO]) == SKATER_AVAILABLE) {
        map->marker_states[MARKER_BENTEN_CRUSH] = MARKER_OPEN;
    }
    if (game_settings.story_clear_count) {
        map->marker_states[MARKER_GRIND_CITY] = MARKER_OPEN;
    }

    /* the cursor starts on the first MARKER_OPEN marker, or on
     * MARKER_SHIBUYA_1 when none is open */
    map->selected = MARKER_SHIBUYA_1;
    for (i = 0; i < MAP_MARKERS; ++i) {
        if ((unsigned char)((signed char *)map->marker_states)[(unsigned)i] ==
            0) {
            map->selected = i;
            break;
        }
    }
    map->show_cover = garage->new_character;
}
