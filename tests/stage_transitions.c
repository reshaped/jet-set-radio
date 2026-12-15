#include <assert.h>
#include "task/stage.h"

/* the task IDs of the two area loaders, which attract_areas.c names for
 * itself */
#define TASK_AREA_LOADER_A 2205
#define TASK_AREA_LOADER_B 2206

static Scene scene;
static TransitionStep *expected;
/* find_task finds a live task on query number blocking_query, counted from
 * 1. at 0, every query finds none */
static int queries, requests, blocking_query, order;

int area_loader_id;

void scene_load_mission_set(Scene *owner)
{
}
void scene_load_promo(Scene *owner)
{
}
void scene_wait_attract_skater(Scene *owner)
{
}
void transition_update(Task *task)
{
}
void transition_destroy(Task *task)
{
}
void transition_draw(Task *task)
{
}
void transition_init(Task *task, void *arg)
{
}

Task *find_task(int id)
{
    if (scene.step == scene_load_skater) {
        assert(queries < 2);
        assert(id == (queries == 0 ? TASK_TRANSITION : TASK_DEMO_STAGE_LOADER));
    } else {
        assert(scene.step == scene_load_attract_skater);
        assert(queries == 0 && id == area_loader_id);
    }
    ++queries;
    return blocking_query == queries ? &scene.task : 0;
}

int enter_scene(int id)
{
    assert(id == SCENE_STAGE && order == 0);
    order = 1;
    return 0;
}

void prepare_transition(int mask)
{
    assert(mask == TEXTURE_ALL && order == 1);
    order = 2;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(parent == &scene.task && id == TASK_TRANSITION &&
           size == sizeof(Transition) && flags == 0);
    assert(update == transition_update && draw == transition_draw);
    assert(init == transition_init && destroy == transition_destroy);
    assert(expected == arg && requests == 0);
    if (scene.step == scene_load_mission) {
        assert(order == 2 && queries == 0);
        order = 3;
    } else {
        assert(queries == (scene.step == scene_load_skater ? 2 : 1));
        assert(!blocking_query);
    }
    ++requests;
    return parent;
}

void show_loading_screen(void)
{
    assert(order == 3 && scene.step == scene_load_mission);
    order = 4;
}

static void check_character(SceneStep step, SceneStep next, int checks)
{
    for (blocking_query = 0; blocking_query <= checks; ++blocking_query) {
        scene.step = step;
        queries = requests = 0;
        step(&scene);
        assert(scene.step == (blocking_query ? step : next));
        assert(requests == !blocking_query);
        assert(queries == (blocking_query ? blocking_query : checks));
    }
}

int main(void)
{
    static const int mission_counts[] = {12, 12, 12, 4, 6, 6, 1};
    int group, index, character, mission = 0;

    for (group = 0; group < 7; ++group) {
        for (index = 0; index < mission_counts[group]; ++index) {
            scene.step = scene_load_mission;
            scene.selection.stage_group = group;
            scene.selection.stage_index = index;
            expected = stage_groups[group][index];
            /* a mission's script first runs LOAD_MISSION_DATA on its number.
             * TRANSITION_END ends it */
            assert(expected[0].command == LOAD_MISSION_DATA &&
                   expected[0].value == mission);
            assert(expected[1].command == TRANSITION_END);
            ++mission;
            order = queries = requests = 0;
            scene.step(&scene);
            assert(order == 4 && requests == 1 &&
                   scene.step == scene_load_mission_set);
        }
    }

    for (character = 0; character < 17; ++character) {
        scene.selection.character = character;
        expected = skater_steps[character];
        check_character(scene_load_skater, scene_load_promo, 2);
        expected = skater_base_steps[character];
        for (area_loader_id = TASK_AREA_LOADER_A;
             area_loader_id <= TASK_AREA_LOADER_B; ++area_loader_id) {
            check_character(scene_load_attract_skater,
                            scene_wait_attract_skater, 1);
        }
    }
    return 0;
}
