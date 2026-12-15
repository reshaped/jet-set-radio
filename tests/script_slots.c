#include <assert.h>
#include "event/script_model.h"

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

static void actors(void)
{
    ScriptActor first = {.slot = 3}, replacement = {.slot = 3}, other = {0};
    Motion motion = {0};
    script_actors[0] = &other;
    script_actors[3] = &first;
    position_script_actor(3, 1, 2, 3);
    assert(first.position.y == 2);
    seek_script_actor_motion(3, &motion, 5);
    assert(first.motion == &motion && first.frame == 5 &&
           first.state == ACTOR_SEEK);
    clear_script_actor(3);
    assert(!get_script_actor(3) && (first.task.flags & TASK_DELETE));
    script_actors[3] = &replacement;
    destroy_script_actor(&first.task);
    assert(get_script_actor(3) == &replacement);
    destroy_script_actor(&replacement.task);
    assert(!get_script_actor(3) && get_script_actor(0) == &other);
    clear_script_actor(0);
    assert(!get_script_actor(-1) && !get_script_actor(SCRIPT_ACTORS));
    position_script_actor(3, 0, 0, 0);
    play_script_actor_once(-1, &motion);
    clear_script_actor(SCRIPT_ACTORS);
}

static void models(void)
{
    ScriptModel first = {.slot = 1}, replacement = {.slot = 1};
    Motion clip = {0};
    KeyMotion keys = {0};
    script_models[1] = &first;
    set_script_model_motion(1, &clip);
    assert(first.motion == &clip && first.state == MODEL_PLAY_TO_RESET);
    set_script_model_keys(1, &keys);
    assert((first.flags & MODEL_KEYS) && first.keys == &keys && !first.motion);
    loop_script_model_motion(1, &clip);
    assert(!(first.flags & MODEL_KEYS) && !first.keys && first.motion == &clip);
    assert(first.state == ACTOR_LOOP && first.frame == 0);
    clear_script_model(1);
    assert(!script_models[1] && (first.task.flags & TASK_DELETE));
    script_models[1] = &replacement;
    destroy_script_model(&first);
    assert(script_models[1] == &replacement);
    destroy_script_model(&replacement);
    assert(!script_models[1]);
    position_script_model(1, 0, 0, 0);
    play_script_model_once(SCRIPT_ACTORS, &clip);
    clear_script_model(-1);
}

int main(void)
{
    actors();
    models();
    return 0;
}
