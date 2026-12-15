#include <assert.h>
#include "event/demo_ending.h"
#include "event/demo_replay.h"
#include "object/scene_load.h"
#include "task/transition_tables.h"
#include "draw/fade.h"

void ending_replay(DemoEnding *);

static Scene scene;
static SceneLoad load;
static DemoEnding ending;
static Task child;
static StagePair load_group[3], replay_group[3];
static int busy, created, deleted, transition, attract, cleanups;

StagePair *stage_groups[STAGE_GROUP_COUNT];
StagePair stage_variants[64];
TransitionStep demo_player_steps[SKATER_COUNT][STEPS_PER_SKATER];
DemoPair demo_stage_steps, demo_replay_steps;
int area_loader_id = 42;

Task *find_task(int id)
{
    if (id == TASK_SCENE) {
        return &scene.task;
    }
    assert(id == TASK_TRANSITION || id == TASK_DEMO_REPLAY ||
           id == area_loader_id);
    return id == busy ? &child : 0;
}

void delete_task(Task *task)
{
    assert(task == &load.task && load.state == LOAD_DONE);
    ++deleted;
}

void transition_update(Task *task)
{
    (void)task;
}
void transition_draw(Task *task)
{
    (void)task;
}
void transition_init(Task *task, void *arg)
{
    (void)task;
    (void)arg;
}
void transition_destroy(Task *task)
{
    (void)task;
}
void update_demo_replay(Task *task)
{
    (void)task;
}
void init_demo_replay(Task *task, void *arg)
{
    (void)task;
    (void)arg;
}
void destroy_demo_replay(Task *task)
{
    (void)task;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    TransitionStep *script = arg;
    assert(!busy && !flags);
    assert(parent == (created < 2 ? &load.task : &ending.task));
    if (id == TASK_TRANSITION) {
        assert(update == transition_update && draw == transition_draw);
        assert(init == transition_init && destroy == transition_destroy &&
               size == sizeof(Transition));
        switch (created) {
        case 0:
            assert(script == load_group[2]);
            break;
        case 1:
        case 4:
            assert(script == stage_variants[9]);
            break;
        case 2:
            assert(script[0].command == 70 && script[1].value == 71);
            break;
        case 3:
            assert(script == replay_group[1]);
            break;
        case 5:
            assert(script == demo_player_steps[8]);
            break;
        case 6:
            assert(script[0].command == 80 && script[1].value == 81);
            break;
        default:
            assert(0);
        }
    } else {
        assert(id == TASK_DEMO_REPLAY && created == 7 && transition == 3);
        assert(update == update_demo_replay && !draw &&
               init == init_demo_replay);
        assert(destroy == destroy_demo_replay && size == sizeof(DemoReplay));
        assert(arg == &scene.selection);
    }
    ++created;
    busy = id;
    return &child;
}

int stage_variant(void)
{
    return 9;
}
int stage_initial_cell(void)
{
    return 13;
}

static int lookup(int cell)
{
    assert(cell == 13 && !attract);
    ++attract;
    return 24;
}

AttractCheck district_cell_areas[7] = {[2] = lookup};

void start_area_loading(int group_id)
{
    assert(attract == 1 && group_id == 2);
    ++attract;
}

void load_area_textures(Task *parent, int data)
{
    assert(attract == 2 && parent == &scene.task && data == 24);
    ++attract;
    busy = area_loader_id;
}

void uncover_screen(void)
{
    assert(!transition && created == 3);
    ++transition;
}
void show_loading_screen(void)
{
    assert(transition == 1);
    ++transition;
}
void hide_loading_screen(void)
{
    assert(transition == 2);
    ++transition;
}

void njSetBackColor(unsigned a, unsigned b, unsigned c)
{
    assert(!cleanups && a == 0xff000000 && b == a && c == a);
    ++cleanups;
}

void release_list_textures(int n)
{
    assert(cleanups == 1 && n == TEXTURE_RELEASE_ALL);
    ++cleanups;
}
void request_trail_clear(void)
{
    assert(cleanups == 2);
    ++cleanups;
}
void stop_area_loading(void)
{
    assert(cleanups == 3);
    ++cleanups;
}
void release_batch_textures(int n)
{
    assert(cleanups == 4 && n == BATCH_STAGE);
    ++cleanups;
}
void clear_queues(void)
{
    assert(cleanups == 5);
    ++cleanups;
}

void set_ending_state(DemoEnding *task, int state)
{
    assert(task == &ending && cleanups == 6 && state == ENDING_LAST_DEMO);
    task->state = state;
    task->step = 0;
}

int main(void)
{
    int i;

    stage_groups[STAGE_FINAL] = replay_group;
    stage_groups[STAGE_GRIND_SQUARE] = load_group;
    scene.selection.stage_group = STAGE_GRIND_SQUARE;
    scene.selection.stage_index = 2;
    scene.selection.sequence = 1;
    scene.selection.character = 8;
    load.scene = &scene;
    for (i = LOAD_START; i <= LOAD_DONE; ++i) {
        assert(load.state == i && !deleted);
        if (i == LOAD_WAIT_TRANSITION || i == LOAD_WAIT_GROUP ||
            i == LOAD_WAIT_VARIANT) {
            busy = TASK_TRANSITION;
            update_scene_load(&load);
            assert(load.state == i);
            busy = 0;
        }
        update_scene_load(&load);
    }
    assert(deleted == 1 && created == 2);

    demo_stage_steps.steps[0].command = 70;
    demo_stage_steps.steps[1].value = 71;
    demo_replay_steps.steps[0].command = 80;
    demo_replay_steps.steps[1].value = 81;
    ending.state = ENDING_REPLAY;
    ending_replay(&ending);
    assert(scene.selection.stage_group == STAGE_SHIBUYA &&
           scene.selection.stage_index == 1 && !scene.selection.sequence);
    scene.selection.sequence = 2;
    for (i = 1; i <= 9; ++i) {
        assert(ending.step == i);
        if (i <= 7) {
            assert(busy);
            ending_replay(&ending);
            assert(ending.step == i);
            busy = 0;
        }
        ending_replay(&ending);
    }
    assert(ending.state == ENDING_LAST_DEMO && !ending.step && created == 8 &&
           attract == 3);
    return 0;
}
