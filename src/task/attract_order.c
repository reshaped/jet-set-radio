#include "runtime.h"
#include "task/stage.h"

int attract_order[ATTRACT_SKATERS];
unsigned attract_cursor;

void scene_choose_attract_skater(Scene *scene)
{
    unsigned i;
    int other, temp;
    /* the round trip through a float is exact, so count is ATTRACT_SKATERS */
    float size = ATTRACT_SKATERS;
    int count = (int)size;
    if (!attract_cursor) {
        for (i = 0; i < ATTRACT_SKATERS; i++) {
            attract_order[i] = attract_characters[i];
        }
        /* each slot swaps with any slot, itself included, so some orders
         * come up more often than others */
        for (i = 0; i < ATTRACT_SKATERS; i++) {
            other = count * ((float)rand() / RAND_RANGE);
            temp = attract_order[i];
            attract_order[i] = attract_order[other];
            attract_order[other] = temp;
        }
    }
    scene->selection.character = attract_order[attract_cursor];
    attract_cursor++;
    attract_cursor %= ATTRACT_SKATERS;
    scene->step = scene_load_attract_mission;
}

void scene_load_attract_mission(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        /* each district's attract run loads the last mission of its row of
         * stage_groups */
        int mission_indices[] = {11, 11, 11, 3, 5, 5};
        CREATE_TRANSITION(
            &scene->task,
            stage_groups[scene->selection.sequence]
                        [mission_indices[scene->selection.sequence]]);
        scene->step = scene_load_attract_set;
    }
}
