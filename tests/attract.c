#include <assert.h>
#include "task/stage.h"

extern unsigned attract_cursor;
extern int attract_order[ATTRACT_SKATERS];
static int draws, loading, selected;
static Task transition;

int rand(void)
{
    /* rand alternates 0 and 32767, the least and the most the console's rand
     * returns. the shuffle scales it by 1 / 32768. at 32767 it must still
     * pick a skater inside attract_order */
    return draws++ & 1 ? 32767 : 0;
}

Task *find_task(int id)
{
    assert(id == TASK_TRANSITION);
    return loading ? &transition : 0;
}

void transition_update(Task *task)
{
}
void transition_draw(Task *task)
{
}
void transition_init(Task *task, void *arg)
{
}
void transition_destroy(Task *task)
{
}
void scene_load_attract_set(Scene *scene)
{
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    TransitionStep *steps = arg;
    assert(id == TASK_TRANSITION && size == sizeof(Transition) && flags == 0);
    assert(steps[0].command == LOAD_MISSION_DATA &&
           steps[1].command == TRANSITION_END);
    selected = steps[0].value;
    return &transition;
}

int main(void)
{
    static const int expected[] = {11, 23, 35, 39, 45, 51};
    Scene scene = {0};
    int pass, i;
    for (pass = 0; pass < 3; ++pass) {
        int seen = 0;
        /* each pass calls rand ATTRACT_SKATERS times and shows every skater
         * once. seen then gathers all ten bits, 0x3ff */
        for (i = 0; i < ATTRACT_SKATERS; ++i) {
            scene_choose_attract_skater(&scene);
            assert(draws == ATTRACT_SKATERS * (pass + 1));
            assert(attract_cursor == (i + 1) % ATTRACT_SKATERS);
            assert(scene.step == scene_load_attract_mission);
            assert(scene.selection.character >= 0 &&
                   scene.selection.character < 10);
            assert(scene.selection.character == attract_order[i]);
            seen |= 1 << scene.selection.character;
        }
        assert(seen == 0x3ff);
    }
    for (i = 0; i < 6; ++i) {
        scene.selection.sequence = i;
        scene.step = scene_load_attract_mission;
        selected = -1;
        loading = 1;
        scene.step(&scene);
        assert(selected == -1 && scene.step == scene_load_attract_mission);
        loading = 0;
        scene.step(&scene);
        assert(selected == expected[i] && scene.step == scene_load_attract_set);
    }
    return 0;
}
