#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "task/draw.h"
#include "camera/view.h"
#include "task/pool.h"
#ifdef DREAMCAST
#include "profile.h"
#endif
#ifdef NONMATCHING
#include "camera/view_commands.h"
#include "stages/motion_prop.h"
#endif

static int fail_alloc, allocated, depth, matrices, lights;
static int collision_checks, trail_clears, trail_draws;
static int updates[8], draws[8], destroyed[8], destroy_count;
static int playbacks, commands_freed, camera_restores;
static float displacement;
static float matrix_x, saved_x[32];

Camera current_camera;

void *syMalloc(unsigned size)
{
    if (fail_alloc) {
        return 0;
    }
    allocated++;
    void *ptr = malloc(size);
    assert(ptr);
    memset(ptr, 0xa5, size);
    return ptr;
}

void syFree(void *ptr)
{
    assert(ptr);
    allocated--;
    free(ptr);
}

float game_sqrt(float x)
{
    return sqrtf(x);
}
float horizontal_distance(Vec3 *a, Vec3 *b);
int approach_angle(int angle, int target, int step);
int signed_angle(int value);
int angle_delta(int from, int to);
float approach_value(float value, float target, float step);

int njPushMatrixEx(void)
{
    if (depth == 32) {
        return 0;
    }
    saved_x[depth++] = matrix_x;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth > 0);
    matrix_x = saved_x[--depth];
    return 1;
}
#ifdef NONMATCHING
typedef NinjaMatrix MatrixArg;
#else
typedef float MatrixArg[4];
#endif
void njUnitMatrix(MatrixArg *matrix)
{
    if (matrix) {
        const float identity[4][4] = {{1}, {0, 1}, {0, 0, 1}, {0, 0, 0, 1}};
        memcpy(matrix, identity, sizeof(identity));
    } else {
        matrix_x = 0;
    }
}
void njSetMatrix(MatrixArg *dest, MatrixArg *src)
{
    memcpy(dest, src, sizeof(float[4][4]));
}
void njMultiMatrix(MatrixArg *dest, MatrixArg *src)
{
    assert(!dest && src);
    matrices++;
}

void njTranslateEx(Vec3 *v)
{
    displacement += v->x;
    matrix_x += v->x;
}
float njScalor(Vec3 *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}
void njInitCamera(Camera *camera)
{
    assert(camera == &current_camera);
}
void njSetCheapShadowMode(int mode)
{
    assert(mode == 128);
}
void njFadeDisable(void)
{
}
void setup_view_cone(Camera *camera)
{
    assert(camera == &current_camera);
}
void default_lights(void)
{
    lights++;
}
void check_collisions(void)
{
    collision_checks++;
}
void init_collisions(void)
{
}
void clear_collisions(void)
{
}
void free_retired_trails(void)
{
}
#ifndef NONMATCHING
void clear_fpu_registers(void)
{
}
#endif
void request_trail_clear(void)
{
    trail_clears++;
}
static unsigned timer_reads, timer_count;

unsigned syTmrGetCount(void)
{
    ++timer_reads;
    return timer_count;
}
unsigned syTmrDiffCount(unsigned start, unsigned end)
{
    return end - start;
}
unsigned syTmrCountToMicro(unsigned count)
{
    return count;
}

void init_trail_queue(void)
{
}
void init_camera_cells(void)
{
}
void init_effect_map(void)
{
}
void reset_plane_contacts(void)
{
}
void reset_target_queries(void)
{
}
void reset_regions(void)
{
}
void reset_follow_volumes(void)
{
}
void reset_respawn_volumes(void)
{
}
void reset_camera_position(void)
{
}
void update_sliding_panel(void)
{
}
void begin_trail_frame(void)
{
}
void resolve_plane_contacts(void)
{
}
void check_target_queries(void)
{
}
void check_regions(void)
{
}
void check_follow_volumes(void)
{
}
void check_respawn_volumes(void)
{
}
void update_effect_setting(void)
{
}
void reset_camera_target(void)
{
}
void update_camera_cell(void)
{
}
void draw_sliding_panel(void)
{
}
#if defined(DREAMCAST) && SHINE_SCENERY
static int shadow_flushes, trails_at_shadow;
static int predraw_saves, predraw_restores, predraw_applies;
void stage_predraw_save(void)
{
    ++predraw_saves;
}
void stage_predraw_restore(void)
{
    ++predraw_restores;
}
void stage_predraw_apply(void)
{
    ++predraw_applies;
}
void draw_deferred_player_shadow(void)
{
    assert(!depth);
    trails_at_shadow = trail_draws;
    ++shadow_flushes;
}
#endif
void draw_trails(void)
{
    ++trail_draws;
}

static void update(Task *task)
{
    timer_count += 3;
    updates[task->id]++;
}
static void draw(Task *task)
{
    timer_count += 5;
    draws[task->id]++;
    if (task->id == 4) {
        request_camera_restore();
    }
}

static void destroy(Task *task)
{
    assert(!find_task(task->id));
    destroyed[destroy_count++] = task->id;
}

static Task *spawn(Task *parent, int id, unsigned flags)
{
    return create_task(parent, update, draw, 0, destroy, sizeof(Task), id,
                       flags);
}

static void replay(Command *cmd)
{
    assert(cmd);
    playbacks++;
    restore_command = 1;
}

static void restore(Command *cmd)
{
    assert(cmd);
    camera_restores++;
}
static void release(Command *cmd)
{
    assert(cmd);
    commands_freed++;
}

static void test_deletion(void)
{
    Task *parent = spawn(0, 3, 0);
    Task *child = spawn(parent, 4, 0);
    spawn(parent, 5, 0);
    setup_task_work(child, 0, 0);
    delete_task(parent);
    update_game();
    assert(destroy_count == 3 && destroyed[0] == 4 && destroyed[1] == 5 &&
           destroyed[2] == 3);
    assert(!allocated && !root_task.task.child && task_used[4]);
    assert(find_free_task_id(3, 6) == 6 && find_free_task_id(3, 5) == 3);

    parent = spawn(0, 3, 0);
    child = spawn(parent, 4, 0);
#ifdef NONMATCHING
    /* a placement kept at rest under the old ancestors ends with the move */
    Task *grandchild = spawn(child, 5, 0);
    child->flags |= TASK_AT_REST;
    grandchild->flags |= TASK_AT_REST;
#endif
    delete_task_reparent_child(parent);
    update_game();
#ifdef NONMATCHING
    assert(!((child->flags | grandchild->flags) & TASK_AT_REST));
#endif
    /* update_game unlinks the child before it moves it up to the root. the
     * unlink marks ID 4 in task_used until the next update_game */
    assert(!find_task(3) && find_task(4) == child && task_used[4]);
    assert(root_task.task.child == child && child->parent == &root_task.task);
    assert(updates[4] == 1);
    delete_task(child);
    update_game();
    assert(!allocated && !depth);
}

static void test_frames(void)
{
    Task *camera = spawn(0, 1, 0);
    Task *alternate = spawn(0, 2, TASK_WHEN_BUSY);
    Task *actor = spawn(0, 4, TASK_WHEN_PAUSED);
    TaskWork *work;
    Command *cmd;
    int checks = collision_checks;
    int i;

    setup_task_work(actor, WORK_REPEAT, 0);
    work = actor->work;
    work->secondary.x = 3;
    draw_tasks(root_task.task.child);
    assert(!draws[4]);
    task_used[TASK_COUNT - 1] = 1;
    update_game();
    assert(!task_used[TASK_COUNT - 1] && !task_used[4]);
    assert(camera_task == camera && alternate_camera == alternate);
    assert(collision_checks == checks + 1 && queue_tail == &scene_commands[0]);
    draw_frame();
    assert(draws[4] == 2 && draws[1] == 2 && !draws[2]);
    assert(displacement == 3 && matrices == 2 && !depth);

    cmd = create_command(camera, restore, 0, release, sizeof(Command));
    assert(cmd && cmd->matrix[0][0] == 1 && cmd->matrix[3][0] == 0);
    actor->flags |= TASK_MATRIX;
    actor->matrix[3][0] = 27;
    cmd = create_command(actor, replay, 0, release, sizeof(Command) + 7);
    assert(cmd && camera_commands[0] && scene_commands[0] == cmd);
    assert(!cmd->next && cmd->execute == replay && cmd->destroy == release);
    assert(!memcmp(cmd->matrix, actor->matrix, sizeof(cmd->matrix)));
    for (i = 0; i < 7; ++i) {
        assert(!((unsigned char *)(cmd + 1))[i]);
    }
    update_game();
    assert(scene_commands[1] == cmd && !scene_commands[0]);
    request_pause = 1;
    queue_frame = 1;
    update_game();
    assert(queue_paused && !queue_tail && !request_pause && trail_clears == 1);
    assert(collision_checks == checks + 2 && scene_commands[1] == cmd);
    assert(!create_command(actor, replay, 0, release, sizeof(Command)));
    draw_frame();
    assert(playbacks == 1 && camera_restores == 2 && draws[4] == 4);
    queue_frame = QUEUE_COUNT;
    draw_frame();
    assert(playbacks == 1 && !depth);

    request_resume = request_busy = 1;
    update_game();
    assert(!queue_paused && queue_busy && trail_clears == 2 && !queue_tail);
    draw_frame();
    assert(draws[2] == 1 && draws[4] == 6);
    request_end_busy = 1;
    for (i = 0; i < QUEUE_COUNT - 2; ++i) {
        update_game();
    }
    assert(scene_commands[QUEUE_COUNT - 1] == cmd && !commands_freed);
    update_game();
    assert(commands_freed == 2 && !scene_commands[QUEUE_COUNT - 1]);
    assert(!depth && !lights);
    camera->destroy = alternate->destroy = actor->destroy = 0;
}

#ifdef NONMATCHING
static int passes;

static void draw_offset_pass(Task *task)
{
    int translated = task->work && (task->work->flags & WORK_FOLLOW);
    assert(depth == 1 + translated);
    assert(matrix_x == 3 + 4 * translated + 2 * passes);
    matrix_x = -1;
    ++passes;
}

static int prop_visible;

static void draw_prop(Task *task)
{
    if (!prop_visible) {
        assert(!depth);
        return;
    }
    begin_prop_draw(task);
    draw_offset_pass(task);
    end_prop_draw(task);
}

static void test_prop_matrices(void)
{
    Task actor = {.id = 3, .draw = draw_prop, .flags = PROP_DRAW_FLAGS};
    TaskWork work = {.flags = WORK_REPEAT, .secondary = {2}};
    int before = matrices;
    matrix_x = 3;
    passes = 0;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && matrices == before);
    prop_visible = 1;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && matrices == before + 1 && passes == 1);
    actor.work = &work;
    work.flags |= WORK_FOLLOW;
    work.offset.x = 4;
    passes = 0;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && matrices == before + 3 && passes == 2);
    passes = 0;
}

static void test_matrix_saves(void)
{
    Task actor = {.id = 4, .draw = draw_offset_pass};
    TaskWork work = {.flags = WORK_REPEAT, .offset = {4}, .secondary = {2}};
    matrix_x = 3;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && passes == 1);
    actor.work = &work;
    passes = 0;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && passes == 2);
    work.flags |= WORK_FOLLOW;
    passes = 0;
    draw_tasks(&actor);
    assert(!depth && matrix_x == 3 && passes == 2);
}
#endif

#ifdef DREAMCAST
static void draw_camera(Task *task)
{
    timer_count += 7;
    draw(task);
}

static void test_profile(void)
{
    ReadoutSample sample;
    unsigned reads;
    find_task(TASK_CAMERA)->draw = draw_camera;
    profile_reset(1);
    timer_count = -1U;
    update_game();
    draw_frame();
    draw_frame();
    profile_sample(&sample, 1, 2);
    /* each time is how far timer_count rises across a callback. profile_sample
     * averages update times over the 1 tick and draw times over the 2
     * pictures. update averages 9: it adds 3 for each of the three tasks in
     * the tick. draw averages 10: it adds 5 for each of the actor's two passes
     * in a picture. draw_camera averages 24: it adds 12 with the draw it
     * calls, and runs twice a picture. it runs at each picture's start and
     * again after the actor requests a camera restore */
    assert(sample.steps[0].id == (unsigned)(uintptr_t)update);
    assert(sample.steps[0].time == 9 && !sample.steps[1].time);
    assert(sample.draws[0].id == (unsigned)(uintptr_t)draw_camera);
    assert(sample.draws[0].time == 24);
    assert(sample.draws[1].id == (unsigned)(uintptr_t)draw);
    assert(sample.draws[1].time == 10 && !sample.draws[2].time);
    profile_sample(&sample, 1, 0);
    assert(!sample.steps[0].time && !sample.draws[0].time);

    profile_reset(0);
    reads = timer_reads;
    draw_tasks(root_task.task.child);
    assert(timer_reads == reads);
}
#endif

#if defined(DREAMCAST) && SHINE_SCENERY
static int calls[TASK_COUNT];
static int draw_order[TASK_COUNT], draw_seq;

static void count_draw(Task *task)
{
    draw_order[task->id] = ++draw_seq;
    ++calls[task->id];
}

/* TASK_STAGE predraws ahead of TASK_PLAYER, whether the root's children or
 * its slot name it. Its children still draw after TASK_PLAYER, and the
 * skater's shadow follows the trails. */
static void test_stage_predraw(void)
{
    Task *saved = root_task.task.child;
    Task *camera = camera_task;
    Task view = {.id = TASK_CAMERA, .draw = count_draw};
    Task stage = {
        .id = TASK_STAGE, .parent = &root_task.task, .draw = count_draw};
    Task prop = {.id = TASK_SHARED_FIRST, .parent = &stage, .draw = count_draw};
    Task player = {.id = TASK_PLAYER, .draw = count_draw};
    TaskWork repeat = {.flags = WORK_REPEAT, .secondary.x = 3};
    camera_task = &view;
    root_task.task.child = &player;
    player.work = &repeat;
    player.next = &stage;
    stage.child = &prop;
    /* A full stack leaves the stage for the ordinary draw pass. */
    depth = 32;
    predraw_saves = predraw_restores = 0;
    predraw_stage_task(&player);
    assert(depth == 32 && !predraw_saves && !predraw_restores);
    depth = 0;
    for (int listed = 0; listed < 2; ++listed) {
        memset(calls, 0, sizeof calls);
        predraw_saves = predraw_restores = predraw_applies = 0;
        shadow_flushes = trail_draws = 0;
        tasks[TASK_STAGE] = listed ? &stage : 0;
        draw_frame();
        assert(calls[view.id] == 1 && calls[stage.id] == 1 && !depth);
        assert(calls[player.id] == 2 && calls[prop.id] == 1);
        assert(draw_order[stage.id] < draw_order[player.id]);
        assert(draw_order[player.id] < draw_order[prop.id]);
        assert(predraw_saves == 1 && predraw_restores == 1 &&
               predraw_applies == 1);
        assert(shadow_flushes == 1 && trail_draws == 1 &&
               trails_at_shadow == 1);
    }
    tasks[TASK_STAGE] = 0;
    root_task.task.child = saved;
    camera_task = camera;
}
#endif

static void test_helpers(void)
{
    unsigned char bytes[66];
    unsigned i, n;
    Vec3 a = {0, 5, 0}, b = {3, -5, 4};
    for (n = 0; n <= 64; ++n) {
        memset(bytes, 0xff, sizeof(bytes));
        clear_bytes(bytes + 1, n);
        for (i = 0; i < sizeof(bytes); ++i) {
            assert(bytes[i] == (i && i <= n ? 0 : 0xff));
        }
    }
    assert(horizontal_distance(&a, &b) == 5);
    assert(signed_angle(65535) == -1);
    assert(angle_delta(0, 32768) == -32768 && angle_delta(65534, 3) == 5);
    assert(approach_angle(65534, 3, 3) == 65537);
    assert(approach_angle(0, 65530, 2) == -2);
    assert(approach_angle(50, 55, 6) == 55);
    assert(approach_value(1, -1, 0.5F) == 0.5F);
    assert(approach_value(1, 2, 1.5F) == 2);
}

#ifdef NONMATCHING
static void capture_view(Task *task, Command *cmd)
{
    init_view_command((PlayerView *)task, (ViewCommand *)cmd);
}

static void destroy_view(Command *cmd)
{
    free_view_command((ViewCommand *)cmd);
}

static void test_failed_snapshot(void)
{
    PlayerView view = {0};
    view.task.id = TASK_CAMERA;
    queue_tail = &scene_commands[0];
    assert(!create_command(&view.task, restore, 0, 0, sizeof(Command)));
    assert(!free_count);
    assert(!camera_commands[0]);
    queue_tail = 0;
}

static void test_camera_pool(void)
{
    PlayerView view = {0};
    Command *original;
    view.task.id = TASK_CAMERA;
    queue_tail = &scene_commands[0];
    original = create_command(&view.task, restore, 0, 0, sizeof(Command));
    assert(original && free_count == 2);
    assert(!create_command(&view.task, restore, capture_view, destroy_view,
                           sizeof(ViewCommand)));
    assert(camera_commands[0] == original && free_count == 2);
    assert(create_command(&view.task, restore, 0, 0, sizeof(Command)));
    assert(camera_commands[0] != original && free_count == 2);
    clear_queues();
    assert(!camera_commands[0] && !queue_tail && free_count == 3);
}
#endif

static void test_pool(void)
{
    void *blocks[POOL_CAPACITY];
    int i;
    assert(free_count == POOL_CAPACITY);
    for (i = 0; i < POOL_CAPACITY; ++i) {
        blocks[i] = allocate_block(sizeof(Command));
    }
    assert(!free_count);
    i = 0;
#ifdef NONMATCHING
    test_failed_snapshot();
    for (; i < 3; ++i) {
        free_block(blocks[i]);
    }
    assert(!allocate_block(128));
    test_camera_pool();
#endif
    for (; i < POOL_CAPACITY; ++i) {
        free_block(blocks[i]);
    }
    assert(free_count == POOL_CAPACITY);
}

int main(void)
{
    test_helpers();
    init_task_system();
    test_deletion();
#ifdef NONMATCHING
    fail_alloc = 1;
    init_pool();
    assert(!allocate_block(sizeof(Command)) && !free_count);
    finish_pool();
    fail_alloc = 0;
#endif
    init_pool();
    test_pool();
    test_frames();
#ifdef NONMATCHING
    test_prop_matrices();
    test_matrix_saves();
#endif
#ifdef DREAMCAST
    test_profile();
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
    test_stage_predraw();
#endif
    shutdown_task_system();
    assert(free_count == POOL_CAPACITY);
    finish_pool();
#ifdef NONMATCHING
    assert(!allocate_block(sizeof(Command)) && !free_count);
    finish_pool();
#endif
    assert(!allocated && !root_task.task.child);
    return 0;
}
