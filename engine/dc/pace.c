/* Elastic 60 Hz frame scheduler for Shine's 2-FB + 2-TA chip-isolated ring.
 * Draws an interpolated Midpoint picture at VBlank 1 and Final at VBlank 2. */
#include <dc/timing.h>
#include <shine/dc_hw.h>
#include "cache.h"
#include "meter.h"
#include "route.h"
#include "shine_stage.h"
#include "port.h"
#include "preferences.h"
#include "game.h"
#include "timing.h"
#include "input/input.h"
#include "task/draw.h"
#include "collision/scan.h"
#include "camera/view_commands.h"
#include "draw/matrix.h"
#include "draw/render.h"
#include "hud/hud_meters.h"
#include "stages/group.h"
#include "stages/lights.h"
#include "stages/stage_cells.h"
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"

extern unsigned _rnext;
extern unsigned _nj_wait_vsync_in_, _nj_wait_vsync_out_;
uint32_t ninja_last_flip_release(uint32_t start, uint32_t end);

enum { NOTICE_TICKS = 2 * GAME_TICKS_PER_SECOND };

Presentation presentation;

static unsigned hidden_buttons;
static unsigned notice_ticks;
static const char *notice;

#if SHINE_SCENERY
static enum ReadoutPage route_page;
static Task *route_camera;
static unsigned render_errors;
enum { ROUTE_TICKS = 10 * GAME_TICKS_PER_SECOND };
_Static_assert((int)ROUTE_TICKS <= ROUTE_MAX_TICKS,
               "route percentile capacity");
static struct {
    RouteSample sample;
    unsigned warmup, start, shown, blank, update, paths, pending_paths;
    ShineHwFlip mid, last;
    PictureCost midpoint, final;
    int active, pending, split, invalid;
} route;

static int measuring_route(void)
{
    return route.active && route.sample.ticks < ROUTE_TICKS;
}
#endif

static int drawing_midpoint;

int port_is_midpoint(void)
{
    return drawing_midpoint;
}

void port_step_lights(void)
{
    if (!drawing_midpoint) {
        step_cell_lighting();
    } else if (cell_light_enabled) {
        njCalcVector(NULL, &cell_direction, &camera_light_direction);
        port_unit(&camera_light_direction);
    }
}

void port_draw_patrol_car(Task *task)
{
    PatrolCar *vehicle = (PatrolCar *)task;
    if (!drawing_midpoint) {
        draw_patrol_car(vehicle);
        return;
    }
    EnemyTask *enemy = vehicle->driver->enemy;
    unsigned flags = enemy->flags;
    draw_patrol_car(vehicle);
    enemy->flags = flags;
}

void port_draw_police_bike(Task *task)
{
    PoliceBike *vehicle = (PoliceBike *)task;
    if (!drawing_midpoint) {
        draw_police_bike(vehicle);
        return;
    }
    EnemyTask *enemy = vehicle->driver->enemy;
    unsigned flags = enemy->flags;
    draw_police_bike(vehicle);
    enemy->flags = flags;
}

void port_draw_sedan(Task *task)
{
    Sedan *vehicle = (Sedan *)task;
    if (!drawing_midpoint) {
        draw_sedan(vehicle);
        return;
    }
    EnemyTask *enemy = vehicle->driver->enemy;
    unsigned flags = enemy->flags;
    draw_sedan(vehicle);
    enemy->flags = flags;
}

static int port_controls(void)
{
    enum {
        SHORTCUT_BUTTONS = PAD_UP | PAD_DOWN | PAD_RIGHT,
        TRIGGER_THRESHOLD = 180
    };
    Buttons *pad = &buttons[0];
    int toggle_route = 0;
#if SHINE_SCENERY
    const unsigned reset = PAD_START | PAD_A | PAD_B | PAD_X | PAD_Y;
    if ((pad->held & reset) == reset) {
        hidden_buttons = 0;
        return route.active;
    }
    if (route.active && (pad->held & PAD_START)) {
        toggle_route = 1;
    }
#endif
    if (triggers[0].left >= TRIGGER_THRESHOLD &&
        triggers[0].right >= TRIGGER_THRESHOLD) {
        unsigned shortcuts = SHORTCUT_BUTTONS;
#if SHINE_SCENERY
        if (route.active) {
            shortcuts = PAD_X;
            if (!measuring_route()) {
                shortcuts |= PAD_UP;
            }
        } else if (presentation.page >= READOUT_TIMES &&
                   !(pad->held & PAD_START)) {
            shortcuts |= PAD_X;
        }
#endif
        unsigned command = pad->pressed & shortcuts;
        if (command) {
#if SHINE_SCENERY
            if (command & PAD_X) {
                command = PAD_X;
                hidden_buttons |= PAD_L | PAD_R;
                toggle_route = 1;
                notice = 0;
            } else if (route.active && (command & PAD_UP)) {
                route.sample.details ^= 1;
                hidden_buttons |= PAD_L | PAD_R;
                command = 0;
            }
#endif
            if (command & PAD_RIGHT) {
                presentation.wide ^= 1;
                port_choose_wide();
                notice = presentation.wide ? "16:9" : "4:3";
            }
            if (command & PAD_DOWN) {
                presentation.smooth ^= 1;
                port_choose_smooth();
                presentation.hold_ticks = 0;
                notice = presentation.smooth ? ADAPTIVE_FPS " AUTO"
                                             : FIXED_FPS " FIXED";
            }
            if (command & PAD_UP) {
                presentation.page = (presentation.page + 1) % READOUT_COUNT;
                notice = 0;
            }
            hidden_buttons |= SHORTCUT_BUTTONS | command;
            notice_ticks = notice ? NOTICE_TICKS : 0;
        }
    }
    if (hidden_buttons) {
        unsigned mask = hidden_buttons;
        if (!triggers[0].left && !triggers[0].right && !(pad->held & mask)) {
            hidden_buttons = 0;
        }
        triggers[0] = (Triggers){0};
        pad->held &= ~mask;
        pad->pressed &= ~mask;
        pad->released &= ~mask;
    }
    return toggle_route;
}

enum WaitWork { WAIT_NONE, WAIT_CAPTURE, WAIT_RESTORE, WAIT_HITS };
static enum WaitWork wait_work;
static int captured_on_wait;

static struct {
    int pending;
    unsigned duration, end;
} hits;

static void scan_hits(void)
{
    unsigned start = syTmrGetCount();
    check_collisions();
    hits.end = syTmrGetCount();
    hits.duration = hits.end - start;
}

static void finish_hits(void)
{
    hits.pending = 0;
    if (presentation.page == READOUT_CACHE) {
        cache_begin(CACHE_UPDATE_TAIL);
    }
    scan_hits();
    if (presentation.page == READOUT_CACHE) {
        cache_end(CACHE_UPDATE_TAIL);
    }
}

static void clear_wait(void)
{
    shine_hw_set_wait_callback(0, 0);
    wait_work = WAIT_NONE;
}

static void prepare_on_wait(void *arg)
{
    (void)arg;
    enum WaitWork work = wait_work;
    if (work == WAIT_RESTORE && hits.pending) {
        wait_work = WAIT_HITS;
    } else {
        clear_wait();
    }
    TimingPhase previous = timing_begin(TIMING_PREPARE);
    if (work == WAIT_CAPTURE) {
        port_capture();
        captured_on_wait = 1;
    } else if (work == WAIT_RESTORE) {
        port_restore();
    } else if (work == WAIT_HITS) {
        finish_hits();
    }
    timing_end(previous);
}

static void schedule_wait(enum WaitWork work)
{
    wait_work = work;
    shine_hw_set_wait_callback(prepare_on_wait, 0);
}

static unsigned picture_start, draw_time;

static void draw_scene(void)
{
    wide_draw = presentation.wide && !render_enabled();
    wide_anchor = WIDE_MIDDLE;
    begin_display();
#if (defined(DREAMCAST) || defined(SHINE_WORLD_TEST)) && SHINE_SCENERY
    shine_stage_begin_picture();
#endif
    draw_frame();
#if (defined(DREAMCAST) || defined(SHINE_WORLD_TEST)) && SHINE_SCENERY
    if (measuring_route() && !route.warmup) {
        route.paths |= shine_stage_path();
    }
#endif
    end_display();
    if (wide_draw) {
        njSetAspect(1, 1);
    }
    port_restore_cone();
    wide_anchor = WIDE_MIDDLE;
    wide_draw = 0;
}

static __attribute__((noinline)) void draw_panel(void)
{
#if SHINE_SCENERY
    if (route.active) {
        if (!render_enabled()) {
            readout_route(&route.sample);
        }
        return;
    }
#endif
    readout_draw(presentation.page, notice_ticks ? notice : 0, meter_sample());
}

static void draw_picture(void)
{
    unsigned start = presentation.page ? syTmrGetCount() : 0;
    if (presentation.page == READOUT_CACHE) {
        cache_begin(CACHE_DRAW);
    }
    draw_scene();
    if (presentation.page == READOUT_CACHE) {
        cache_end(CACHE_DRAW);
    }
    if (presentation.page) {
        draw_time = syTmrGetCount() - start;
    }
    if (presentation.page == READOUT_TASKS) {
        meter_lists();
    }
    int panel = presentation.page || notice_ticks;
#if SHINE_SCENERY
    panel |= route.active && !measuring_route();
#endif
    if (panel) {
        draw_panel();
    }
    presentation.pictures++;
}

static PictureCost finish_picture(int midpoint)
{
    const volatile ShineHwStats *st = shine_hw_stats();
    unsigned release =
        ninja_last_flip_release(_nj_wait_vsync_in_, _nj_wait_vsync_out_);
    PictureCost cost = {.cpu = _nj_wait_vsync_in_ - picture_start,
                        .ta = st->ta_wait,
                        .render = st->shown_render_time,
                        .dma = st->dma_time,
                        .dma_bytes = st->dma_bytes};
#if SHINE_SCENERY
    if (midpoint && measuring_route()) {
        route.mid = shine_hw_last_flip();
    }
#endif
    if (presentation.page) {
        unsigned flip = release - _nj_wait_vsync_in_;
        if (midpoint && hits.duration) {
            int tail = (int)(hits.end - release);
            meter_step_tail(hits.duration, tail > 0 ? (unsigned)tail : 0);
        }
        meter_picture(draw_time, cost.cpu + cost.ta, cost.ta, cost.render,
                      flip > cost.ta ? flip - cost.ta : 0);
    }
    picture_start = release;
    return cost;
}

static const char *view_hold(void)
{
    if (!display_enabled || queue_disabled) {
        return "NO PLAY";
    }
    if (queue_paused) {
        return "PAUSED";
    }
    if (queue_busy) {
        return "BUSY CAMERA";
    }
    if (render_enabled()) {
        return "RENDER TO TEXTURE";
    }
    if (hud_timer_countdown_active()) {
        return "COUNTDOWN";
    }
    if (!camera_task || camera_task != tasks[TASK_CAMERA] ||
        !is_player_view_task(camera_task)) {
        return "NO PLAYER CAMERA";
    }
    return 0;
}

#define MIN_HEADING_SQUARE 1e-6F

static const char *camera_hold(PlayerView *view, Camera *last, Vec3 *direction)
{
    const char *hold = view_hold();
    if (hold) {
        return hold;
    }
    if (task_used[TASK_CAMERA] || camera_task != (Task *)view ||
        port_distance(&last->position, &view->current.position) >=
            CUT_DISTANCE ||
        port_dot(&last->direction, &view->current.direction) <= 0.0F) {
        return "CAMERA CUT";
    }
    *direction = port_halfway(last->direction, view->current.direction);
    port_unit(direction);
    float horizontal =
        direction->x * direction->x + direction->z * direction->z;
    return horizontal < MIN_HEADING_SQUARE ? "VERTICAL CAMERA" : 0;
}

typedef struct {
    Camera camera;
    Vec3 light;
    unsigned seed;
    int area, cell;
    Command **tail;
} Redraw;

static Redraw begin_redraw(PlayerView *view)
{
    Redraw saved = {view->current, camera_light_direction,
                    _rnext,        camera_area,
                    camera_cell,   queue_tail};
    queue_tail = 0;
    return saved;
}

static void end_redraw(PlayerView *view, const Redraw *saved)
{
    queue_tail = saved->tail;
    _rnext = saved->seed;
    camera_area = saved->area;
    camera_cell = saved->cell;
    camera_light_direction = saved->light;
    if (tasks[TASK_CAMERA] == (Task *)view && !task_used[TASK_CAMERA]) {
        view->current = saved->camera;
    }
}

static PictureCost draw_midpoint(PlayerView *view, const Camera *last,
                                 const Vec3 *direction)
{
    Redraw saved = begin_redraw(view);
    port_midpoint();
    view->current.position =
        port_halfway(last->position, saved.camera.position);
    view->current.direction = *direction;
    view->current.roll = port_half_angle(last->roll, saved.camera.roll);
    view->current.angle = (last->angle + saved.camera.angle) / 2;
    drawing_midpoint = 1;
    draw_picture();
    drawing_midpoint = 0;
    end_redraw(view, &saved);
    njRenderStart();
    schedule_wait(WAIT_RESTORE);
    njFlipFrameBuffer();
    if (wait_work != WAIT_NONE) {
        enum WaitWork remaining = wait_work;
        clear_wait();
        if (remaining == WAIT_RESTORE) {
            port_restore();
        }
        if (hits.pending) {
            finish_hits();
        }
    }
    PictureCost cost = finish_picture(1);
    return cost;
}

#define TICK_BLANKS 2

/* One warm-up tick after a cut. A >1.5-VBlank spike drops only its midpoint
 * and resumes 60 Hz splitting on the next tick. */
enum { WARMUP_TICKS = 1, UPDATE_SPIKE_LIMIT = BLANK_COUNTS + BLANK_COUNTS / 2 };

static struct {
    unsigned warmup;
} pace;

static void reset_pace(void)
{
    pace.warmup = 0;
    presentation.hold_ticks = 0;
}

#if SHINE_SCENERY
static int live_scene(void)
{
    return !view_hold() && !task_used[TASK_CAMERA] && !task_used[TASK_STAGE] &&
           tasks[TASK_STAGE] && tasks[TASK_PLAYER] && !tasks[TASK_PAUSE_MENU] &&
           !tasks[TASK_RETRY_MENU] && !tasks[TASK_RESULTS] &&
           !tasks[TASK_SAVE_MENU] && !tasks[TASK_AREA_LOADING];
}

void port_check_collisions(void)
{
    if (!presentation.smooth || !live_scene() || tasks[TASK_LOADING] ||
        tasks[TASK_STAGE_MAP] || tasks[TASK_GRAFFITI_MENU]) {
        check_collisions();
    } else if (pace.warmup >= WARMUP_TICKS && !presentation.hold_ticks) {
        hits.pending = 1;
    } else {
        scan_hits();
    }
}

static unsigned render_faults(void)
{
    const volatile ShineHwStats *st = shine_hw_stats();
    return st->list_faults + st->render_timeouts + st->ta_timeouts +
           st->ol_overflows + st->isp_overflows;
}

static int displayed(ShineHwFlip draw, ShineHwFlip next)
{
    return next.displayed == draw.submitted &&
           next.submitted == draw.submitted + 1 &&
           next.shown == draw.shown + 1 && next.blank != draw.blank;
}

static void record_route(unsigned update, const PictureCost *midpoint,
                         PictureCost final)
{
    if (route.warmup) {
        route.paths = 0;
        --route.warmup;
        return;
    }
    ShineHwFlip last = shine_hw_last_flip();
    ShineHwFlip first = midpoint ? route.mid : last;
    RouteSample *sample = &route.sample;
    if (!route.pending) {
        route.start = first.when;
        route.shown = first.shown;
    } else {
        if (!displayed(route.last, first)) {
            route.invalid = 1;
            return;
        }
        sample->scenery_paths |= route.pending_paths;
        route.final.render = first.render;
        route_tick(sample, first.blank - route.blank,
                   route.last.blank - route.blank, route.update,
                   route.split ? &route.midpoint : NULL, route.final);
        if (sample->ticks == ROUTE_TICKS) {
            route_finish(sample, first.shown - route.shown,
                         first.when - route.start);
            return;
        }
    }
    if (midpoint) {
        if (!displayed(first, last)) {
            route.invalid = 1;
            return;
        }
        route.midpoint = *midpoint;
        route.midpoint.render = last.render;
    }
    route.pending_paths = route.paths;
    route.paths = 0;
    route.pending = 1;
    route.split = midpoint != NULL;
    route.blank = first.blank;
    route.last = last;
    route.update = update;
    route.final = final;
}

/* pressed starts a route or closes the current one. A lost controller also
 * closes it, as does a render fault or a scene change while measuring. */
static void switch_route(int pressed, int measured)
{
    if (!route.active) {
        if (!live_scene()) {
            notice = "LIVE PLAY ONLY";
            notice_ticks = NOTICE_TICKS;
            return;
        }
        route_page = presentation.page;
        presentation.page = READOUT_OFF;
        notice_ticks = 0;
        route_camera = camera_task;
        render_errors = render_faults();
        route.active = 1;
        route.paths = route.pending_paths = 0;
        route.pending = route.invalid = 0;
        route.warmup = 1 + WARMUP_TICKS;
        route.sample = (RouteSample){.wide = presentation.wide,
                                     .smooth = presentation.smooth};
        return;
    }
    if (measured && (render_errors != render_faults() || route.invalid)) {
        notice = "RENDER ERROR";
        notice_ticks = NOTICE_TICKS;
    } else if (!pressed && route_connected() &&
               (!measured || (camera_task == route_camera && live_scene()))) {
        return;
    }
    route.active = 0;
    presentation.page = route_page;
}
#endif

int port_frame(void)
{
    enum { NO_PICTURE, FINAL, WARMUP };
    static int wait, pending, switching;
    static unsigned last_blank;
#if SHINE_SCENERY
    static PictureCost midpoint_cost;
    static unsigned last_update, last_faults;
    int measuring = measuring_route();
    unsigned faults = render_faults();
    int failed = faults != last_faults;
    last_faults = faults;
#endif
    const volatile ShineHwStats *st = shine_hw_stats();
    unsigned now, blank, shown;
    do {
        blank = st->blanks;
        shown = st->shown;
        now = syTmrGetCount();
    } while (blank != st->blanks);

    int reset_meter = switching;
    const char *budget = 0;
    if (wait_work != WAIT_NONE) {
        clear_wait();
    }
    if (presentation.hold_ticks) {
        --presentation.hold_ticks;
    }
    if (pending) {
        PictureCost cost = finish_picture(0);
        if (switching) {
            switching = 0;
#if SHINE_SCENERY
        } else if (failed) {
            pace.warmup = 0;
            budget = "RENDER ERROR";
#endif
        } else if (wait == 1) {
            if (blank - last_blank > TICK_BLANKS) {
                ++presentation.late;
            }
        } else if (pending == WARMUP) {
            pace.warmup++;
        }
#if SHINE_SCENERY
        if (measuring) {
            record_route(last_update, wait == 1 ? &midpoint_cost : NULL, cost);
        }
#else
        (void)cost;
#endif
    } else {
        picture_start = now;
    }
    last_blank = blank;
    update_peripherals();

#if SHINE_SCENERY
    int pressed = port_controls();
    if (pressed || route.active) {
        switch_route(pressed, measuring);
    }
    if (!measuring && measuring_route()) {
        reset_pace();
        budget = 0;
        switching = reset_meter = 1;
    }
#else
    port_controls();
#endif
    meter_begin(now, shown, reset_meter);

    int ready = pace.warmup >= WARMUP_TICKS;
    const char *hold = presentation.smooth ? view_hold() : "FIXED";
    PlayerView *view = (PlayerView *)camera_task;
    Camera last;
    Vec3 direction;
    if (!hold) {
        last = view->current;
        if (ready && !captured_on_wait) {
            port_capture();
        }
    }
    captured_on_wait = 0;
    int measure = presentation.page != READOUT_OFF;
    hits.duration = 0;
#if SHINE_SCENERY
    measure |= (!hold && !ready) || measuring_route();
#endif
    int prev_smooth = presentation.smooth, prev_wide = presentation.wide;
    unsigned start = measure ? syTmrGetCount() : 0;
    if (presentation.page == READOUT_CACHE) {
        cache_begin(CACHE_UPDATE);
    }
    update_game();
    if (presentation.page == READOUT_CACHE) {
        cache_end(CACHE_UPDATE);
    }
    if (presentation.smooth != prev_smooth || presentation.wide != prev_wide) {
        notice_ticks = 0;
#if SHINE_SCENERY
        /* A settings load during the update can change the route's mode. */
        if (measuring_route()) {
            route.active = 0;
            presentation.page = route_page;
        }
#endif
    }
    unsigned update = measure ? syTmrGetCount() - start : 0;
    ++presentation.ticks;

#if SHINE_SCENERY
    if (task_used[TASK_STAGE]) {
        reset_pace();
        ready = 0;
        budget = 0;
    }
#endif
    if (!hold) {
        hold = presentation.smooth ? camera_hold(view, &last, &direction)
                                   : "FIXED";
    }
    int live = !hold;
    if (!live) {
        reset_pace();
    } else if (syTmrGetCount() - picture_start >= UPDATE_SPIKE_LIMIT) {
        /* Skip only this tick's midpoint on an extreme simulation spike; keep
         * pace.warmup intact so 60 Hz splitting resumes on the very next tick.
         */
        hold = "UPDATE";
    }

    int split = ready && !hold;
    if (!split && hits.pending) {
        finish_hits();
        update += hits.duration;
    }
#if SHINE_SCENERY
    last_update = update;
#endif
    if (presentation.page) {
        meter_step(update, hold ? hold : budget, split);
    }
    if (wait != (split ? 1 : TICK_BLANKS)) {
        wait = split ? 1 : TICK_BLANKS;
        njSetWaitVsyncCount(wait);
    }
    if (split) {
#if SHINE_SCENERY
        midpoint_cost = draw_midpoint(view, &last, &direction);
        last_update += hits.duration;
#else
        draw_midpoint(view, &last, &direction);
#endif
    }
    pending = NO_PICTURE;
    if (display_enabled) {
        draw_picture();
        pending = (live && !split) ? WARMUP : FINAL;
        if (split || (pending == WARMUP && pace.warmup + 1 >= WARMUP_TICKS)) {
            schedule_wait(WAIT_CAPTURE);
        }
    }
    if (render_enabled()) {
        submit_frame();
    }
    if (notice_ticks) {
        --notice_ticks;
    }
    return 0;
}
