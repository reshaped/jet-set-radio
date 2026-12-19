#include <assert.h>
#include <sh4zam/shz_xmtrx.h>

#define NINJA_ZAM_H
#define ZAM_INLINE static inline
#define ZAM_ASSERT_COMPATIBLE(f)
int _nj_matrix_flag_;
#include "../engine/dc/skater.c"

int display_enabled = 1;
int queue_disabled, queue_busy, queue_paused;
int enemy_bank_refs[ENEMY_BANK_COUNT];
Task *tasks[TASK_COUNT], *camera_task;
static Task view;
static int baked, district = STAGE_BENTEN, play = PLAY_STORY, direct = 1;

int shine_stage_baked_active(void)
{
    return baked;
}
int scenery_cells_stage(void)
{
    return district;
}
int get_play_state(void)
{
    return play;
}
int opaque_list_direct(void)
{
    return direct;
}
int is_player_view_task(const Task *task)
{
    return task == &view;
}
void draw_player(Player *player)
{
    (void)player;
}

int main(void)
{
    Model model, other;
    Player player = {.model = &model};
    PlayerInput input = {.setup.mode = INPUT_PAD};
    Task stage = {0};
    player.task.draw = (TaskCallback)draw_player;
    player.task.parent = tasks[TASK_PLAYER_INPUT] = &input.task;
    tasks[TASK_PLAYER] = &player.task;
    tasks[TASK_PLAY] = tasks[TASK_STAGE] = &stage;
    camera_task = tasks[TASK_CAMERA] = &view;
    assert(skater_opaque_allowed(&model));
    assert(!skater_opaque_allowed(&other));
    assert(!skater_opaque_allowed(NULL));
    input.setup.mode = INPUT_SEQUENCE;
    assert(!skater_opaque_allowed(&model));
    input.setup.mode = INPUT_PAD;

    /* A vehicle may draw after the skater, before its first TM write. */
    for (int i = 0; i < ENEMY_BANK_COUNT; ++i) {
        enemy_bank_refs[i] = 1;
        int paired = i == ENEMY_TANK || i == ENEMY_HELICOPTER ||
                     i == ENEMY_HEAVY_HELICOPTER;
        assert(skater_opaque_allowed(&model) == !paired);
        enemy_bank_refs[i] = 0;
    }
    /* Benten-cho and Grind Square have no city shadow volumes, so solid
     * skater strips promote to opaque. Baked districts drop theirs. */
    district = STAGE_GRIND_SQUARE;
    assert(skater_opaque_allowed(&model));
    district = STAGE_SHIBUYA;
    assert(!skater_opaque_allowed(&model));
    assert(!actors_opaque_allowed());
    baked = 1;
    assert(skater_opaque_allowed(&model));
    assert(actors_opaque_allowed());
    direct = 0;
    assert(!skater_opaque_allowed(&model));
    direct = 1;
    district = -1;
    assert(!skater_opaque_allowed(&model));
    district = STAGE_EXTRA;
    assert(!skater_opaque_allowed(&model));
    district = STAGE_KOGANE;
    play = PLAY_PREVIEW;
    assert(!skater_opaque_allowed(&model));
    play = PLAY_JET_GRAFFITI;
    assert(skater_opaque_allowed(&model));
    queue_paused = 1;
    assert(!skater_opaque_allowed(&model));
    queue_paused = 0;
    tasks[TASK_DEMO_REPLAY] = &stage;
    assert(!skater_opaque_allowed(&model));
    tasks[TASK_DEMO_REPLAY] = NULL;
    camera_task = tasks[TASK_CAMERA] = &stage;
    assert(!skater_opaque_allowed(&model));
    camera_task = tasks[TASK_CAMERA] = &view;
    tasks[TASK_PLAY] = NULL;
    assert(!skater_opaque_allowed(&model));
    return 0;
}
