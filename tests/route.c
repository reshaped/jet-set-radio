/* Drive the real port_frame through measured routes on a simulated display. */
#include <assert.h>
#include <stddef.h>
#include <shine/dc_hw.h>
#include "cache.h"
#include "meter.h"
#include "port.h"
#include "route.h"
#include "shine_stage.h"
#include "timing.h"
#include "camera/view_commands.h"
#include "draw/matrix.h"
#include "input/input.h"
#include "input/peripheral.h"
#include "task/draw.h"
#include "stages/stage_cells.h"

static volatile ShineHwStats fake_hw_stats;
Uint32 _nj_wait_vsync_in_, _nj_wait_vsync_out_;
Buttons buttons[INPUT_PAD_COUNT];
Triggers triggers[INPUT_PAD_COUNT];
Task *tasks[TASK_COUNT], *camera_task;
int task_used[TASK_COUNT], display_enabled = 1;
int queue_disabled, queue_busy, queue_paused;
int wide_draw, camera_area, camera_cell;
Vec3 camera_light_direction;
float wide_anchor;
unsigned _rnext;
static Command *history;
Command **queue_tail = &history;

enum { ROUTE_WARMUP = 2 };
static PlayerView view;
static unsigned clock_count, previous_gpu, updates, polls;
static unsigned game_buttons, overlays, results;
static int wrong_picture, delay_display;
static RouteSample route;
static int wait_blanks, offscreen;
static unsigned scans, midpoint_draws, deferred, wait_passes = 2;
static int interpolated;
static ShineHwCallback on_wait;
static void *on_wait_arg;
static Peripheral pad = {.support = 1};

const volatile ShineHwStats *shine_hw_stats(void)
{
    return &fake_hw_stats;
}

const Peripheral *pdGetPeripheral(unsigned device)
{
    assert(device == CONTROLLER_A);
    return &pad;
}

void shine_hw_set_two_buffers(bool two)
{
    (void)two;
}

void check_collisions(void)
{
    assert(scans + 1 == updates && !interpolated);
    if (midpoint_draws == updates) {
        assert(!tasks[TASK_STAGE_MAP] && !tasks[TASK_LOADING] &&
               !tasks[TASK_GRAFFITI_MENU]);
        ++deferred;
    }
    ++scans;
    clock_count += 200;
}

void update_game(void)
{
    game_buttons = buttons[0].pressed;
    ++updates;
    clock_count += 3300;
    port_check_collisions();
}

static unsigned scene_path;
void shine_stage_begin_picture(void)
{
}
unsigned shine_stage_path(void)
{
    return scene_path;
}

void draw_frame(void)
{
    assert(queue_tail == (port_is_midpoint() ? NULL : &history));
    if (port_is_midpoint()) {
        midpoint_draws = updates;
    } else {
        assert(scans == updates && !interpolated);
    }
    clock_count += 500;
}

void readout_route(const RouteSample *sample)
{
    route = *sample;
    ++results;
}

static void step(unsigned press)
{
    triggers[0] = press ? (Triggers){255, 255} : (Triggers){0};
    unsigned held = press ? press | PAD_L | PAD_R : 0;
    buttons[0] = (Buttons){.pressed = press, .held = held};
    unsigned before = updates;
    unsigned reads = polls;
    unsigned start = clock_count;
    assert(!port_frame() && polls == reads + 1 && updates == before + 1);
    if (!presentation.smooth) {
        assert(wait_blanks == 2);
    }

    /* The game calls njRenderStart before the flip's timer starts. */
    clock_count += 30;
    _nj_wait_vsync_in_ = clock_count;
    fake_hw_stats.blanks += delay_display;
    delay_display = 0;
    /* A newer render can complete before the game reads the counters. */
    fake_hw_stats.render_time = 777;
    fake_hw_stats.shown_render_time = previous_gpu;
    fake_hw_stats.ta_wait = 100;
    fake_hw_stats.ta_time = 400;
    fake_hw_stats.dma_time = 120;
    fake_hw_stats.dma_bytes = 1024;
    previous_gpu = 400;
    clock_count = start + 2 * BLANK_COUNTS;
    _nj_wait_vsync_out_ = clock_count;
    fake_hw_stats.blanks += wait_blanks;
    ++fake_hw_stats.shown;
}

static void check_time(ReadoutTime time, unsigned mean, unsigned peak)
{
    assert(time.mean == mean && time.peak == peak);
}

static void warm_up_route(void)
{
    for (unsigned i = 0; i < ROUTE_WARMUP; ++i) {
        step(i ? 0 : PAD_X);
        assert(!presentation.hold_ticks && wait_blanks == 2);
        assert(!game_buttons && !presentation.page);
    }
}

static void play_route(void)
{
    enum { TICKS = 10 * GAME_TICKS_PER_SECOND };
    enum ReadoutPage page = presentation.page;
    int wide = presentation.wide;
    int split = presentation.smooth;
    unsigned panels = overlays, screens = results;
    /* Neither the panel's cooldown nor its last render belongs to the route. */
    if (split) {
        presentation.hold_ticks = 4 * GAME_TICKS_PER_SECOND;
        previous_gpu = 2 * BLANK_COUNTS;
    }
    scene_path = SHNW_EXIT;
    warm_up_route();
    /* The slow transfer on the last warm-up flip must stay out of the peaks. */
    fake_hw_stats.ta_wait = 900;
    previous_gpu = 30000; /* Last warm-up render. */
    fake_hw_stats.shown = ~0U - 10;
    fake_hw_stats.blanks = 0;
    for (unsigned i = 0; i < TICKS; ++i) {
        /* The page shortcut belongs to the game here. */
        unsigned press = i == 0 ? PAD_UP : 0;
        scene_path = i == TICKS - 1 ? SHNW_TEXTURE : SHNW_DRAWN;
        step(press);
        assert(wait_blanks == (split ? 1 : 2));
        assert(game_buttons == press);
        assert(!presentation.page);
        /* The first midpoint misses one blank. */
        if (split && i == 0) {
            ++fake_hw_stats.blanks;
            clock_count += BLANK_COUNTS;
            _nj_wait_vsync_out_ = clock_count;
        }
    }
    /* The last final render also misses one blank. The next flip is
     * necessary to see it. Neither following submission belongs here. */
    scene_path = SHNW_DISC;
    previous_gpu = 17000;
    delay_display = 1;
    step(0);
    assert(overlays == panels && results == screens);
    fake_hw_stats.ta_wait = 20000;
    step(0);
    assert(results > screens && overlays == panels);
    assert(route.scenery_paths == (SHNW_DRAWN | SHNW_TEXTURE));
    scene_path = 0;
    assert(route.wide == wide);
    assert(route.smooth == split && route.splits == (split ? TICKS : 0));
    assert(route.ticks == TICKS && route.blanks == 2 * TICKS + split + 1);
    assert(route.slowest_tick == 3);
    assert(route.shown == (split ? 2 * TICKS : TICKS));
    assert(route.mid_gaps == split && route.final_gaps == split);
    assert(route.fps == (1 + split) * GAME_TICKS_PER_SECOND);
    check_time(route.update, 3500, 3500);
    /* Each picture pays 200 for flip callbacks, 500 to draw and 30 to
     * submit. The split runs 200 of the update's 3500 during the flip. */
    check_time(route.busy, split ? 2530 : 4330, split ? 4230 : 4330);
    check_time(route.ta, split ? 150 : 100, split ? 200 : 100);
    check_time(route.dma, split ? 180 : 120, split ? 240 : 120);
    assert(route.dma_bytes == (split ? 2560 : 1024));
    assert(route.gpu_over == 1 && route.busy_over == 0);
    unsigned excess = 17000 - 400;
    check_time(route.render, (split ? 500 : 400) + excess / route.shown, 17000);
    check_time(route.mid_render, split ? 600 : 0, split ? 600 : 0);
    check_time(route.final_render, split ? 400 + excess / TICKS : 0,
               split ? 17000 : 0);
    check_time(route.midpoint, split ? 4230 : 0, split ? 4230 : 0);
    check_time(route.final, split ? 830 : 0, split ? 830 : 0);
    assert(!route.details && route.first_gap.tick == (split ? 1 : TICKS));
    assert(route.first_gap.mid_blanks == (split ? 2 : 0));
    assert(route.first_gap.final_blanks == (split ? 1 : 3));
    assert(route.first_gap.final.render == (split ? 400 : 17000));
    assert(route.p95.ta == (split ? 200 : 100));
    assert(route.p95.render == (split ? 600 : 400));
    assert(route.p95.cpu == (split ? 4030 : 4230));
    assert(route.worst_pair.tick == split);
    if (split) {
        assert(route.worst_pair.mid.render == 600 && !route.first_single);
        assert(route.mid_p95.cpu == 4030 && route.final_p95.cpu == 730);
        assert(route.mid_p95.render == 600 && route.final_p95.render == 400);
    }

    screens = results;
    step(PAD_B);
    assert(results > screens && game_buttons == PAD_B);
    step(PAD_UP);
    assert(route.details && !game_buttons && !presentation.page);
    step(0);
    step(PAD_UP);
    assert(!route.details && !game_buttons && !presentation.page);
    screens = results;
    step(PAD_X | PAD_UP);
    assert(results == screens && !game_buttons && presentation.page == page);
    assert(presentation.smooth == split && presentation.wide == wide);
}

/* A vertical camera suspends splitting for its tick + 1 warm-up tick
 * (`WARMUP_TICKS = 1`). The preceding final stays in flight across the change
 * to two blanks. */
static void mixed_route(void)
{
    enum { TICKS = 10 * GAME_TICKS_PER_SECOND };
    unsigned screens = results;
    warm_up_route();
    for (unsigned i = 0; i <= TICKS; ++i) {
        view.current.direction.z = i == 8 ? 0 : 1;
        step(0);
        assert(wait_blanks == (i >= 8 && i < 10 ? 2 : 1));
    }
    assert(results == screens);
    step(0);
    assert(results > screens && route.ticks == TICKS);
    assert(route.splits == TICKS - 2 && route.shown == 2 * TICKS - 2);
    assert(route.blanks == 2 * TICKS && route.slowest_tick == 3);
    assert(route.mid_gaps == 0 && route.final_gaps == 1);
    assert(route.first_single == 9 && route.first_gap.tick == 8);
    assert(route.first_gap.mid_blanks == 1 &&
           route.first_gap.final_blanks == 2);
    assert(route.worst_pair.tick == 8);
    check_time(route.mid_render, 600, 600);
    check_time(route.final_render, 400, 400);
    step(PAD_X);
}

static void start_route(void)
{
    step(0);
    warm_up_route();
    step(0);
    assert(!presentation.page);
}

static void cancel_routes(void)
{
    presentation.page = READOUT_FPS;
    step(0);
    step(PAD_X);
    assert(game_buttons == PAD_X && presentation.page == READOUT_FPS);
    presentation.page = READOUT_TIMES;
    start_route();
    step(PAD_X);
    assert(!game_buttons && presentation.page == READOUT_TIMES);
    presentation.page = READOUT_TASKS;
    start_route();
    step(PAD_START);
    assert(game_buttons == PAD_START && presentation.page == READOUT_TASKS);
    start_route();
    unsigned reset = PAD_A | PAD_X | PAD_B | PAD_Y | PAD_START;
    step(reset);
    assert((buttons[0].held & reset) == reset &&
           presentation.page == READOUT_TASKS);
    start_route();
    pad.support = 0;
    step(0);
    assert(presentation.page == READOUT_TASKS);
    pad.support = 1;
    start_route();
    queue_paused = 1;
    step(0);
    assert(presentation.page == READOUT_TASKS);
    queue_paused = 0;
    start_route();
    ++fake_hw_stats.ta_timeouts;
    step(0);
    assert(presentation.page == READOUT_TASKS);

    /* A reused picture with plausible counters still invalidates the run. */
    start_route();
    step(0);
    wrong_picture = 1;
    step(0);
    wrong_picture = 0;
    assert(presentation.page == READOUT_TASKS);

    /* A camera change on the last measured tick invalidates the run too. */
    unsigned before = results;
    warm_up_route();
    for (unsigned i = 0; i < 10 * GAME_TICKS_PER_SECOND; ++i) {
        step(0);
    }
    camera_task = NULL;
    step(0);
    assert(presentation.page == READOUT_TASKS && results == before);
    camera_task = &view.task;
}

static void rounded_rate(void)
{
    unsigned blanks = 20 * GAME_TICKS_PER_SECOND;
    RouteSample sample = {.ticks = blanks / 2, .blanks = blanks};
    route_finish(&sample, blanks - 1, blanks * BLANK_COUNTS);
    assert(sample.fps == 2 * GAME_TICKS_PER_SECOND);
    assert(sample.shown == sample.blanks - 1);
}

static void percentiles(void)
{
    /* Opposite CPU and GPU orderings and repeated TA costs. */
    for (unsigned ticks = 1; ticks <= ROUTE_MAX_TICKS; ++ticks) {
        RouteSample sample = {0};
        for (unsigned i = 0; i < ticks; ++i) {
            PictureCost mid = {
                .cpu = 2 * i + 1, .ta = 200, .render = 2 * (ticks - i)};
            PictureCost final = {.cpu = 2 * i + 2,
                                 .render = 2 * (ticks - i) - 1};
            route_tick(&sample, 2, 1, 0, &mid, final);
        }
        route_finish(&sample, 2 * ticks, 2 * ticks * BLANK_COUNTS);
        unsigned all = 2 * ticks - 2 * ticks / 20;
        unsigned rank = ticks - ticks / 20;
        assert(sample.p95.cpu == all && sample.p95.render == all);
        assert(sample.mid_p95.cpu == 2 * rank - 1 &&
               sample.final_p95.cpu == 2 * rank);
        assert(sample.mid_p95.render == 2 * rank &&
               sample.final_p95.render == 2 * rank - 1);
        assert(sample.p95.ta == 200 && sample.mid_p95.ta == 200 &&
               !sample.final_p95.ta);
        assert(!sample.first_gap.tick && sample.worst_pair.tick == ticks);
    }
}

int main(void)
{
    percentiles();
    camera_task = tasks[TASK_CAMERA] = &view.task;
    Task stage, player;
    tasks[TASK_PLAYER] = &player;
    tasks[TASK_STAGE] = &stage;

    /* A route starts only in live play. */
    presentation.page = READOUT_TIMES;
    queue_paused = 1;
    step(PAD_X);
    queue_paused = 0;
    offscreen = 1;
    step(PAD_X);
    offscreen = 0;
    tasks[TASK_PAUSE_MENU] = &stage;
    step(PAD_X);
    tasks[TASK_PAUSE_MENU] = NULL;
    assert(presentation.page == READOUT_TIMES && !results);

    view.current.direction.z = 1;
    presentation.smooth = 1;
    for (int i = 0; i < 2; ++i) {
        step(0);
    }
    assert(wait_blanks == 1);
    /* No wait, a restore only, and both callbacks. All three owe the
     * final draw the restored pose and exactly one completed scan. */
    unsigned before = deferred;
    wait_passes = 0;
    step(0);
    wait_passes = 1;
    step(0);
    wait_passes = 2;
    step(0);
    assert(deferred == before + 3);
    int blocked[] = {TASK_STAGE_MAP, TASK_GRAFFITI_MENU, TASK_LOADING};
    for (unsigned i = 0; i < sizeof blocked / sizeof blocked[0]; ++i) {
        tasks[blocked[i]] = &player;
        step(0);
        tasks[blocked[i]] = NULL;
        assert(deferred == before + 3 && wait_blanks == 1);
    }
    presentation.page = READOUT_PHASES;
    play_route();
    mixed_route();
    /* A cheap panel render must not qualify a split early, either. */
    start_route();
    assert(wait_blanks == 1);
    step(PAD_X);
    assert(presentation.page == READOUT_PHASES);
    presentation.smooth = 0;
    presentation.wide = 1;
    step(0);
    presentation.page = READOUT_CACHE;
    clock_count = ~0U - 16 * BLANK_COUNTS;
    play_route();
    cancel_routes();
    rounded_rate();
    return 0;
}

unsigned syTmrGetCount(void)
{
    return clock_count;
}

ShineHwFlip shine_hw_last_flip(void)
{
    unsigned shown = fake_hw_stats.shown;
    /* Cross both display counters' 32-bit wrap even on a 64-bit host. */
    unsigned blank = (unsigned)fake_hw_stats.blanks - 10;
    return (ShineHwFlip){.submitted = shown + 1,
                         .displayed = shown - wrong_picture,
                         .shown = shown,
                         .blank = blank,
                         .when = blank * BLANK_COUNTS,
                         .render = fake_hw_stats.shown_render_time};
}

uint32_t ninja_last_flip_release(uint32_t start, uint32_t end)
{
    /* The vblank callbacks run for 200 counts after the release. */
    (void)start;
    return end - 200;
}

unsigned ninja_list_words(unsigned list)
{
    (void)list;
    return 0;
}

void update_peripherals(void)
{
    ++polls;
}
int render_enabled(void)
{
    return offscreen;
}
int hud_timer_countdown_active(void)
{
    return 0;
}
int is_player_view_task(const Task *task)
{
    return task == &view.task;
}
void njSetWaitVsyncCount(int n)
{
    wait_blanks = n;
}
void submit_frame(void)
{
    assert(offscreen);
}
void begin_display(void)
{
}
void end_display(void)
{
}
void port_restore_cone(void)
{
}
void njSetAspect(float x, float y)
{
    (void)x;
    (void)y;
}
void readout_draw(int page, const char *notice, const ReadoutSample *sample)
{
    (void)page;
    (void)notice;
    (void)sample;
    ++overlays;
}
void njFlipFrameBuffer(void)
{
    assert(wait_blanks == 1);
    _nj_wait_vsync_in_ = clock_count;
    fake_hw_stats.blanks += delay_display;
    delay_display = 0;
    fake_hw_stats.render_time = 888;
    fake_hw_stats.shown_render_time = previous_gpu;
    fake_hw_stats.ta_wait = 200;
    fake_hw_stats.ta_time = 500;
    fake_hw_stats.dma_time = 240;
    fake_hw_stats.dma_bytes = 4096;
    previous_gpu = 600;
    for (unsigned i = 0; i < wait_passes && on_wait; ++i) {
        on_wait(on_wait_arg);
    }
    clock_count = _nj_wait_vsync_in_ + 7500;
    _nj_wait_vsync_out_ = clock_count;
    ++fake_hw_stats.blanks;
    ++fake_hw_stats.shown;
}
void njRenderStart(void)
{
    clock_count += 30;
}
void port_capture(void)
{
}
void port_midpoint(void)
{
    assert(!interpolated);
    interpolated = 1;
}
void port_restore(void)
{
    assert(interpolated);
    interpolated = 0;
}
float port_distance(Vec3 *a, Vec3 *b)
{
    (void)a;
    (void)b;
    return 0;
}
float port_dot(Vec3 *a, Vec3 *b)
{
    (void)a;
    (void)b;
    return 1;
}
Vec3 port_halfway(Vec3 a, Vec3 b)
{
    (void)b;
    return a;
}
float port_unit(Vec3 *v)
{
    (void)v;
    return 1;
}
int port_half_angle(int a, int b)
{
    (void)b;
    return a;
}
void shine_hw_set_wait_callback(ShineHwCallback callback, void *argument)
{
    on_wait = callback;
    on_wait_arg = argument;
}
