#include <assert.h>
#include <string.h>
#include "input/input.h"
#include "object/stage_play.h"
#include "task/stage_task.h"
#include "task/attract_readiness.h"
#include "task/transition_tables.h"

ReplayScripts attract_replays;
StageSteps stage_primary_steps, stage_secondary_steps;
StageGroups stage_group_index;
StageChecks stage_attract_checks;
AttractCheck district_cell_areas[7];
int area_loader_id = 2205;
Buttons buttons[4];
Task *graffiti_reader;

static MainTask root;
static StageTask stage;
static Scene scene;
static Task child;
static int present, idle, active, can_reset, resets, effect_count;
static int play, primary, secondary, textures, ready, loaded, released;
static int begun, prepared, finished, covered, deleted, partition;
static TransitionStep *expected_row;
static unsigned expected_steps;

int input_active(void)
{
    return active;
}
int idle_allowed(void)
{
    return 1;
}
int can_leave_card_menu(void)
{
    return can_reset;
}
void reset_game(MainTask *m)
{
    assert(m == &root);
    ++resets;
}
Task *start_idle(Task *p)
{
    assert(p == &root.task);
    ++idle;
    return &child;
}
void scene_update(Scene *s)
{
    (void)s;
}
void scene_init(Scene *s)
{
    (void)s;
}
void scene_enter_title(Scene *s)
{
    (void)s;
}
void set_lcd_mode(int mode)
{
    assert(mode == 0);
}
void njSetBackColor(unsigned a, unsigned b, unsigned c)
{
    assert(a == 0xff37640a && b == a && c == a);
}
void transition_init(Task *t, void *arg)
{
    (void)t;
    (void)arg;
}
void transition_update(Task *t)
{
    (void)t;
}
void transition_destroy(Task *t)
{
    (void)t;
}
void transition_draw(Task *t)
{
    (void)t;
}
void init_stage_preview(Task *t, void *arg)
{
    (void)t;
    (void)arg;
}
void init_play_task(Task *t, void *arg)
{
    (void)t;
    (void)arg;
}
void destroy_play_task(Task *t)
{
    (void)t;
}
void update_play_task(Task *t)
{
    (void)t;
}
void show_loading_screen(void)
{
    ++begun;
}
void hide_loading_screen(void)
{
    ++finished;
}
void cover_screen(void)
{
    ++covered;
}
void prepare_transition(int mask)
{
    assert(mask == TEXTURE_ALL);
    ++prepared;
}
void release_list_textures(int id)
{
    partition = id;
}
int stage_primary_id(void)
{
    return primary;
}
int stage_partner_id(void)
{
    return secondary;
}
int stage_texture_group(void)
{
    return textures;
}
int select_stage_record(int id)
{
    assert(id == 0);
    return 1;
}
int select_mission_set(int id)
{
    assert(id == 0);
    return 1;
}
int get_play_state(void)
{
    return play;
}
void start_area_loading(int group)
{
    assert(group == stage.group);
}
void use_area_heap_buffers(int mode)
{
    assert(mode == 0);
}
void stop_area_loading(void)
{
}
void delete_task(Task *task)
{
    assert(task == &stage.task);
    ++deleted;
}
int stage_initial_cell(void)
{
    return 13;
}
static int setup(int data)
{
    assert(data == 13);
    return 42;
}
static int check(int index)
{
    assert(index == 42);
    return ready;
}
int benten_area_zone(int index)
{
    return index + 10;
}
void release_area_textures(int index)
{
    assert(index == released);
    ++released;
}
void load_area_textures(Task *parent, int index)
{
    assert(parent == &stage.task);
    loaded = index;
}

int start_texture_transition(int group, int index)
{
    assert(group == 3 && index == 29);
    return 52;
}

Task *create_graffiti_reader(Task *parent)
{
    assert(parent == &scene.task);
    ++effect_count;
    return &child;
}

Task *find_task(int id)
{
    if (id == TASK_SCENE) {
        return &scene.task;
    }
    return id == present ? &child : 0;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &root.task && update == (TaskCallback)scene_update &&
           !draw);
    assert(init == (TaskCallback)scene_init && !destroy);
    assert(size == sizeof(Scene) && id == TASK_SCENE &&
           flags == TASK_WHEN_DISABLED);
    return &scene.task;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    if (id == TASK_TRANSITION) {
        assert(parent == (expected_steps == 9 ? &root.task : &stage.task));
        assert(update == transition_update && draw == transition_draw);
        assert(init == transition_init && destroy == transition_destroy &&
               size == sizeof(Transition) && !flags);
        assert(expected_row && arg != expected_row);
        assert(!memcmp(arg, expected_row,
                       expected_steps * sizeof(TransitionStep)));
        expected_row = 0;
    } else {
        assert(parent == &stage.task && id == 25 && arg == stage.selection);
        assert(update == update_play_task && !draw &&
               destroy == destroy_play_task);
        assert(init ==
               (stage.state == 17 ? init_stage_preview : init_play_task));
        assert(size == sizeof(PlayTask) && flags == TASK_WHEN_DISABLED);
    }
    return &child;
}

static void expect_script(TransitionStep *steps, unsigned count)
{
    unsigned i;
    expected_row = steps;
    expected_steps = count;
    for (i = 0; i < count; ++i) {
        steps[i] = (TransitionStep){(int)i + 1, 100 - (int)i};
    }
}

static void test_main(void)
{
    main_task_update(&root);
    assert(root.state == 1);
    root.timer = 8999;
    main_task_update(&root);
    assert(!idle && root.timer == 9000);
    main_task_update(&root);
    assert(idle == 1);
    present = TASK_IDLE;
    main_task_update(&root);
    assert(idle == 1);
    present = 0;
    buttons[0].held = 0x60e;
    active = 1;
    main_task_update(&root);
    assert(!resets && !root.timer);
    can_reset = 1;
    main_task_update(&root);
    assert(resets == 1 && root.state == 3);
    root.timer = 29;
    main_task_update(&root);
    assert(root.state == 3 && root.timer == 30);
    main_task_update(&root);
    assert(root.state == 4 && !root.timer);

    root.sequence = 4;
    expect_script(attract_replays.rows[4], 9);
    main_task_update(&root);
    assert(!expected_row && begun == 1 && prepared == 1 && root.state == 5);
    present = TASK_TRANSITION;
    main_task_update(&root);
    assert(root.state == 5);
    present = 0;
    main_task_update(&root);
    main_task_update(&root);
    assert(root.state == 7);
    main_task_update(&root);
    assert(root.state == 0 && scene.selection.sequence == 4 &&
           scene.step == scene_enter_title);
    assert(effect_count == 1 && graffiti_reader == &child);

    buttons[0].held = 0;
    root.state = root.reset_requested = 1;
    main_task_update(&root);
    assert(resets == 2 && root.state == 3);
}

static void advance_stage(unsigned expected)
{
    update_stage(&stage.task);
    assert(stage.state == expected);
}

static void test_stage(void)
{
    static SceneSelection selection;
    stage.selection = &selection;
    stage.group = 2;
    primary = 27;
    play = 6;
    advance_stage(2);
    assert(stage.next_state == 17 && stage.primary_id == 27);
    primary = 28;
    expect_script(stage_primary_steps.rows[3], 5);
    advance_stage(3);
    assert(!expected_row && scene.selection.character == 3 &&
           stage.primary_id == 28 && partition == 5);
    present = TASK_TRANSITION;
    advance_stage(3);
    present = 0;
    advance_stage(4);
    advance_stage(5);
    secondary = 16;
    expect_script(stage_secondary_steps.rows[16], 5);
    advance_stage(6);
    assert(!expected_row && stage.partner_id == 16 && partition == 6);
    advance_stage(7);
    advance_stage(8);
    textures = 5;
    stage_group_index.values[5] = 29;
    advance_stage(9);
    assert(stage.transition == 52 && begun == 4);
    present = 52;
    advance_stage(9);
    present = 0;
    advance_stage(10);
    assert(prepared == 2);
    advance_stage(11);

    district_cell_areas[2] = setup;
    stage_attract_checks.entries[2] = check;
    advance_stage(12);
    assert(stage.loaded && loaded == 52 && !released && begun == 4);
    present = area_loader_id;
    advance_stage(12);
    present = 0;
    advance_stage(13);
    advance_stage(17);
    present = 25;
    advance_stage(18);
    assert(stage.child == &child && covered == 1 && finished == 1);
    present = 0;
    advance_stage(1);

    play = 0;
    advance_stage(2);
    assert(stage.next_state == 20);
    advance_stage(4);
    advance_stage(5);
    advance_stage(7);
    advance_stage(8);
    advance_stage(10);
    advance_stage(11);
    ready = AREA_LOADING;
    advance_stage(12);
    assert(released == ATTRACT_COUNT && begun == 5);
    stage.state = 11;
    ready = AREA_READY;
    advance_stage(13);
    advance_stage(20);
    advance_stage(1);
    assert(covered == 2 && finished == 2);
    play = 9;
    advance_stage(2);
    assert(stage.next_state == 14);
    stage.state = 1;
    stage.mission = -1;
    advance_stage(23);
    advance_stage(23);
    assert(deleted == 1);
}

int main(void)
{
    test_main();
    test_stage();
    return 0;
}
