#include "task/transition.h"
#include "menu/logo.h"
#include "task/stage.h"

#include <assert.h>
#include <string.h>

static Scene scene;
static int in_transition, scene_id, logos, transitions;
static TransitionStep received[2];

void update_logo(Task *task)
{
}
void draw_logo(Task *task)
{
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
void scene_enter_opening_logo(Scene *scene)
{
}

Task *find_task(int id)
{
    if (id == TASK_TRANSITION) {
        return in_transition ? &scene.task : 0;
    }
    assert(id == TASK_LOGO);
    return logos ? &scene.task : 0;
}

int enter_scene(int id)
{
    return scene_id = id;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &scene.task && id == TASK_LOGO &&
           size == sizeof(LogoTask));
    assert(update == update_logo && draw == draw_logo && !init && !destroy &&
           !flags);
    ++logos;
    return 0;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    assert(parent == &scene.task && id == TASK_TRANSITION &&
           size == sizeof(Transition) && !flags);
    assert(update == transition_update && draw == transition_draw);
    assert(init == transition_init && destroy == transition_destroy);
    memcpy(received, arg, sizeof(received));
    ++transitions;
    return 0;
}

int main(void)
{
    static const unsigned next[] = {STAGE_KOGANE, STAGE_BENTEN, STAGE_BANTAM,
                                    STAGE_BANTAM, STAGE_SHIBUYA};
    static const int replays[] = {0, 1, 2, 2, 3};
    int i;
    for (i = 0; i < 5; i++) {
        scene_id = transitions = logos = 0;
        scene.selection.sequence = i;
        scene.step = scene_start_logo;
        in_transition = 1;
        scene.step(&scene);
        assert(!logos && !transitions && !scene_id &&
               scene.step == scene_start_logo);
        in_transition = 0;
        scene.step(&scene);
        assert(scene.step == scene_wait_logo);
        assert(scene_id == SCENE_LOGO && logos == 1 &&
               scene.selection.sequence == next[i]);
        assert(transitions == (next[i] != STAGE_BANTAM));
        if (transitions) {
            assert(received[0].command == LOAD_STAGE &&
                   (unsigned)received[0].value == next[i]);
            assert(received[1].command == TRANSITION_END && !received[1].value);
        }
        scene.step(&scene);
        assert(scene.step == scene_wait_logo);
        logos = 0;
        scene.step(&scene);
        assert(scene.step == scene_load_replay);
        scene.selection.sequence = i;
        transitions = 0;
        in_transition = 1;
        scene.step(&scene);
        assert(!transitions && scene.step == scene_load_replay);
        in_transition = 0;
        scene.step(&scene);
        assert(transitions == 1 && scene.step == scene_enter_opening_logo);
        assert(received[0].command == LOAD_REPLAY &&
               received[0].value == replays[i]);
        assert(received[1].command == TRANSITION_END && !received[1].value);
    }
    return 0;
}
