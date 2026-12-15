#include "draw/ninja_state.h"
#include "motion/math.h"
#include "menu/stage_map.h"

void end_map_scan(StageMap *map)
{
    map->scanning = 0;
}

int nearest_marker(StageMap *map, float low, float high, float low2,
                   float high2)
{
    int i, best = map->selected;
    float distance = MARKER_SEARCH_DISTANCE;
    Model *current = *map_anchors[best];
    float x = current->position.x;
    float y = current->position.y;

    for (i = 0; i < MAP_MARKERS; ++i) {
        if (i != map->selected && !map->marker_states[i]) {
            Model *marker = *map_anchors[i];
            float dx = marker->position.x - x;
            float dy = marker->position.y - y;
            float angle = game_angle(dy, dx) * 360.0F / 65536.0F;
            if ((angle > low && angle <= high) ||
                (angle >= low2 && angle < high2)) {
                float length = game_sqrt(dx * dx + dy * dy);
                if (distance > length) {
                    distance = length;
                    best = i;
                }
            }
        }
    }
    return best;
}

void draw_stage_map_task(Task *task)
{
    njSetPerspective(MAP_PERSPECTIVE);
    draw_stage_map((StageMap *)task);
}
