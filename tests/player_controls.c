#include <assert.h>
#include "input/input.h"
#include "event/demo_replay.h"
#include "task/stage.h"
#include "player/player_graffiti.h"
#include "player/player_input.h"

/* the flags player_setup.c spawns a stage's skaters with, which it keeps
 * private */
enum {
    STAGE_SKATER = PLAYER_COLLECT_SPRAY | PLAYER_COLLECT_HEALTH |
                   PLAYER_COLLECT_GRAFFITI | PLAYER_LOAD_OVERLAY,
    VIEW_SKATER = STAGE_SKATER | PLAYER_CREATE_VIEW | PLAYER_ACTIVE_VIEW
};

Buttons buttons[INPUT_PAD_COUNT];
Stick sticks[INPUT_PAD_COUNT];
int display_enabled;

int attract_playback;
int slot_input_task_ids[PLAYER_SLOT_COUNT] = {
    TASK_PLAYER_INPUT, TASK_PLAYER_INPUT + 1, TASK_PLAYER_INPUT + 2,
    TASK_PLAYER_INPUT + 3};
int slot_player_task_ids[PLAYER_SLOT_COUNT] = {
    TASK_PLAYER, TASK_PLAYER + 1, TASK_PLAYER + 2, TASK_PLAYER + 3};
int slot_prompt_task_ids[PLAYER_SLOT_COUNT] = {115, 156, 197, 238};
int slot_last_point_task_ids[PLAYER_SLOT_COUNT] = {155, 196, 237, 278};

static DemoReplay demo;
static PlayerInput inputs[PLAYER_SLOT_COUNT];
static int spawned;

Task *find_task(int id)
{
    return id == TASK_DEMO_REPLAY ? &demo.task : 0;
}

Vec3 *stage_spawn_position(void)
{
    static Vec3 position = {10, 20, 30};
    return &position;
}

Angles *stage_spawn_rotation(void)
{
    static Angles rotation = {0, 90, 0};
    return &rotation;
}

void update_player(Player *player)
{
}
void draw_player(Player *player)
{
}
void destroy_player(Player *player)
{
}
void init_player(Task *task, void *arg)
{
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    PlayerSetup *setup = arg;
    if (init == init_player_input) {
        int slot = id - TASK_PLAYER_INPUT;
        assert(slot >= 0 && slot < PLAYER_SLOT_COUNT);
        inputs[slot] = (PlayerInput){0};
        init(&inputs[slot].task, arg);
        return &inputs[slot].task;
    }
    assert(init == init_player && size == sizeof(Player));
    assert(id == setup->task_id && parent == &inputs[id - TASK_PLAYER].task);
    assert(setup->spawn && !setup->event_list && !setup->buffer);
    if (setup->mode == INPUT_PAD) {
        assert(setup->spawn->character == 5 && setup->spawn->position.y == 20);
        assert(setup->spawn->rotation.y == 90);
    }
    ++spawned;
    return parent;
}

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

int get_stage_command_flag(void)
{
    return 0;
}

float horizontal_distance(Vec3 *a, Vec3 *b)
{
    return 0;
}

void player_apply_spawn(PlayerSetup *setup, int set_body_angles)
{
    assert(setup->spawn && !set_body_angles);
}

static void test_player_setup(void)
{
    PlayerSpawn lead = {.first_input.ticks = 4};
    PlayerSpawn guest = {.first_input.ticks = 7};
    ReplayEntry entry = {.play.spawns = {&lead, 0, 0, &guest}};
    demo.entry = &entry;
    attract_playback = 1;
    spawn_attract_players(0);
    assert(spawned == 2);
    assert(inputs[0].cursor == &lead.first_input && inputs[0].remaining == 4);
    assert(inputs[1].cursor == &guest.first_input && inputs[1].remaining == 7);
    assert(inputs[0].setup.flags == VIEW_SKATER &&
           inputs[1].setup.flags == STAGE_SKATER);
    assert(inputs[0].setup.voice_bank == 6 && inputs[1].setup.effect_bank == 4);

    demo.entry = 0;
    spawn_attract_players(0);
    assert(spawned == 2);
    attract_playback = 0;
    spawn_stage_player(0, 5, 0, 0);
    assert(spawned == 3 && inputs[0].setup.mode == INPUT_PAD);
    assert(!inputs[0].setup.spawn && !inputs[0].cursor);
    assert(inputs[0].setup.flags ==
           (VIEW_SKATER | PLAYER_WAIT_FOR_INTRO | PLAYER_VIBRATION));
    buttons[0].held = PAD_A;
    update_player_input(&inputs[0].task);
    assert(player_button_pressed(&inputs[0].task, PLAYER_BUTTON_A));
    update_player_input(&inputs[0].task);
    assert(!player_button_pressed(&inputs[0].task, PLAYER_BUTTON_A));
}

static void test_playback_end(void)
{
    InputRecord end = {.ticks = INPUT_LAST_RECORD};
    int complete = 0;
    PlayerInput input = {.cursor = &end, .complete = &complete};

    input.setup.mode = INPUT_PLAYBACK;
    update_player_input(&input.task);
    assert(complete && (input.task.flags & TASK_DELETE));
    assert(input.cursor == &end);

    input.task.flags = 0;
    input.setup.mode = INPUT_ATTRACT;
    display_enabled = 1;
    update_player_input(&input.task);
    assert(!display_enabled && (input.task.flags & TASK_DELETE));
    assert(input.cursor == &end);
}

static void test_sequence_change(void)
{
    PlayerSpawn first = {.first_input.ticks = INPUT_LAST_RECORD};
    PlayerSpawn second = {.first_input.ticks = 3};
    InputSequence steps[] = {{.spawn = &first},
                             {.spawn = &second, .flags = SEQUENCE_FINISH}};
    PlayerInput input = {
        .cursor = &first.first_input, .active = 1, .sequence = steps};

    input.setup.mode = INPUT_SEQUENCE;
    update_player_input(&input.task);
    assert(input.index == 1 && input.setup.spawn == &second);
    assert(input.cursor == &second.first_input && input.remaining == 3);
    update_player_input(&input.task);
    assert(input.cursor == &second.first_input && input.remaining == 2);
}

static void test_camera_cycle(void)
{
    Player player = {0};
    unsigned mask = (1U << 3) | (1U << 23);
    int i;

    for (i = 0; i < GRAFFITI_CAMERA_COUNT; ++i) {
        player.camera_order[i] = i;
    }
    assert(next_graffiti_camera(&player, 0) == 0);
    assert(next_graffiti_camera(&player, 1U << GRAFFITI_CAMERA_COUNT) == 0);
    assert(next_graffiti_camera(&player, mask) == 3);
    assert(next_graffiti_camera(&player, mask) == 23);
    assert(player.used_cameras == mask);
    assert(next_graffiti_camera(&player, mask) == 3);
    assert(player.used_cameras == (1U << 3));

    /* a walk from the start of the order skips camera 3, which used_cameras
     * still holds */
    player.camera_index = 0;
    assert(next_graffiti_camera(&player, mask) == 23);
    assert(next_graffiti_camera(&player, 1U << 23) == 23);
}

static void test_button_edges(void)
{
    PlayerInput input = {0};

    assert(!player_button_pressed(0, PLAYER_BUTTON_A));
    input.current.buttons = PLAYER_BUTTON_A | PLAYER_BUTTON_L;
    input.previous = PLAYER_BUTTON_L;
    assert(player_button_pressed(&input.task, PLAYER_BUTTON_A));
    assert(!player_button_pressed(&input.task, PLAYER_BUTTON_L));
    assert(player_button_held(&input.task, PLAYER_BUTTON_L));
    input.previous = input.current.buttons;
    input.current.buttons = 0;
    assert(!player_button_pressed(&input.task, PLAYER_BUTTON_A));
}

int main(void)
{
    test_player_setup();
    test_playback_end();
    test_sequence_change();
    test_camera_cycle();
    test_button_edges();
    return 0;
}
