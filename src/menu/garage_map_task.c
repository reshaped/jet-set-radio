#include "task/factories.h"
#include "menu/garage_map.h"
#include "menu/garage_menu.h"
#include "save/settings.h"
#include "task/scene.h"

Task *create_garage_map_task(Task *parent)
{
    return create_task(
        parent, (TaskCallback)update_garage_map_task,
        (TaskCallback)draw_garage_map_task, (TaskCallback)init_garage_map_task,
        destroy_garage_map_task, sizeof(StageMap), TASK_STAGE_MAP, 0);
}

void init_garage_map_task(StageMap *map)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    int i;
    find_task(TASK_GARAGE);
    map->state = MAP_START;
    map->stage_group = scene->selection.stage_group;
    map->stage_index = scene->selection.stage_index;
    for (i = 0; i < GRIND_CITY_MARKERS; ++i) {
        map->marker_states[i] = MARKER_HIDDEN;
        map->frames[i] = 0.0F;
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED) {
        if (game_settings.progress[PROGRESS_BANTAM] != MISSION_CLEARED) {
            map->marker_states[MARKER_BANTAM] = MARKER_OPEN;
        } else if (game_settings.progress[PROGRESS_GRIND_SQUARE] !=
                   MISSION_CLEARED) {
            map->marker_states[MARKER_GRIND_SQUARE] = MARKER_OPEN;
        }
    }
    if (game_settings.story_clear_count) {
        map->marker_states[MARKER_TOKYO] = MARKER_OPEN;
        map->marker_states[MARKER_BANTAM_GRAFFITI] = MARKER_OPEN;
        map->marker_states[MARKER_BANTAM_TECHNIQUE] = MARKER_OPEN;
        map->marker_states[MARKER_BANTAM_CRUSH] = MARKER_OPEN;
        map->marker_states[MARKER_SQUARE_GRAFFITI] = MARKER_OPEN;
        map->marker_states[MARKER_SQUARE_TECHNIQUE] = MARKER_OPEN;
        map->marker_states[MARKER_SQUARE_CRUSH] = MARKER_OPEN;
    }
    map->selected = MARKER_BANTAM;
    for (i = 0; i < GRIND_CITY_MARKERS; ++i) {
        if (!map->marker_states[i]) {
            map->selected = i;
            break;
        }
    }
}
