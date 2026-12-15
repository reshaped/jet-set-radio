#include <assert.h>
#include "task/stage.h"

#define VARIANT_COUNT ((int)(sizeof(stage_variants) / sizeof(*stage_variants)))

static Scene scene;
static int busy, variant, requests, selections;

void scene_load_stage(Scene *owner)
{
}
void scene_load_attract_area(Scene *owner)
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
    assert(id == TASK_TRANSITION);
    return busy ? &scene.task : 0;
}

int stage_variant(void)
{
    assert(!busy);
    ++selections;
    return variant;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    TransitionStep *script = arg;
    assert(parent == &scene.task && update == transition_update &&
           draw == transition_draw);
    assert(init == transition_init && destroy == transition_destroy);
    assert(size == sizeof(Transition) && id == TASK_TRANSITION && !flags);
    assert(script == stage_variants[variant]);
    assert(script[0].command == 18 && script[0].value == variant);
    assert(script[1].command == 34 && !script[1].value);
    ++requests;
    return parent;
}

int main(void)
{
    SceneStep current[] = {scene_load_mission_set, scene_load_attract_set},
              next[] = {scene_load_stage, scene_load_attract_area};
    int i;
    for (i = 0; i < 2; ++i) {
        for (busy = 0; busy < 2; ++busy) {
            for (variant = 0; variant < VARIANT_COUNT; ++variant) {
                scene.step = current[i];
                requests = selections = 0;
                scene.step(&scene);
                assert(scene.step == (busy ? current[i] : next[i]));
                assert(requests == !busy && selections == !busy);
            }
        }
    }
    return 0;
}
