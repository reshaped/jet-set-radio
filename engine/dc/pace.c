/* a tick takes two vertical blanks. port_frame splits a tick when the CPU and
 * the PowerVR have time. its midpoint picture, halfway from the last tick to
 * this one, shows at the first blank. the tick's final picture shows at the
 * second */
#include <kmistat.h>
#include "cache.h"
#include "meter.h"
#include "port.h"
#include "preferences.h"
#include "game.h"
#include "timing.h"
#include "input/input.h"
#include "task/draw.h"
#include "camera/view_commands.h"
#include "draw/render.h"
#include "hud/hud_meters.h"
#include "stages/group.h"
#include "stages/stage_cells.h"
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"

extern unsigned _rnext;
extern Uint32 _nj_wait_vsync_in_, _nj_wait_vsync_out_;

enum { NOTICE_TICKS = 2 * GAME_TICKS_PER_SECOND };

Presentation presentation;

/* a shortcut is both triggers pulled and up, down or right pressed on the
 * D-pad. hiding_shortcut is set when one fires. port_controls then hides the
 * triggers and those buttons from the game. it does so through the first
 * tick that finds them all released */
static int hiding_shortcut;
static unsigned notice_ticks;
static const char *notice;

/* nonzero while the midpoint picture draws, which port_is_midpoint returns */
static int drawing_midpoint;

int port_is_midpoint(void)
{
    return drawing_midpoint;
}

/* stand in for step_cell_lighting, which stages' draw callbacks call to step
 * the cells' light and color fades. the midpoint picture skips it, so each
 * fade steps once a tick */
void port_step_lights(void)
{
    if (!drawing_midpoint) {
        step_cell_lighting();
    }
}

/* draw a patrol car. in the midpoint picture, put its enemy's flags back
 * after the draw, so only the final picture's view changes them. a vehicle's
 * draw records in those flags whether the view culls it. a culled vehicle
 * with ENEMY_STOP_REQUEST set also departs. the flags are saved just before
 * the draw, which covers a vehicle that spawned after port_capture's snapshot
 * too. port_draw_police_bike and port_draw_sedan do the same */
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

static void port_controls(void)
{
    enum {
        SHORTCUT_BUTTONS = PAD_UP | PAD_DOWN | PAD_RIGHT,
        TRIGGER_THRESHOLD = 180
    };
    Buttons *pad = &buttons[0];
    if (triggers[0].left >= TRIGGER_THRESHOLD &&
        triggers[0].right >= TRIGGER_THRESHOLD) {
        unsigned command = pad->pressed & SHORTCUT_BUTTONS;
        if (command) {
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
            hiding_shortcut = 1;
            notice_ticks = notice ? NOTICE_TICKS : 0;
        }
    }
    if (hiding_shortcut) {
        hiding_shortcut = triggers[0].left || triggers[0].right ||
                          (pad->held & SHORTCUT_BUTTONS);
        triggers[0] = (Triggers){0};
        pad->held &= ~SHORTCUT_BUTTONS;
        pad->pressed &= ~SHORTCUT_BUTTONS;
        pad->released &= ~SHORTCUT_BUTTONS;
    }
}

/* after a split tick, main's flip calls capture_on_wait while it waits for
 * the blank. the call comes from the main loop, not an interrupt. so the next
 * tick's snapshot takes time the flip would idle, not the update's.
 * capture_pending is set until the callback runs, and captured_on_wait from
 * then until the next update */
static int captured_on_wait, capture_pending;

static void capture_on_wait(void *arg)
{
    (void)arg;
    kmSetWaitVsyncCallback(0, 0);
    capture_pending = 0;
    port_capture();
    captured_on_wait = 1;
}

static unsigned picture_start, draw_time;

static void draw_picture(void)
{
    unsigned start = syTmrGetCount();
    if (presentation.page == READOUT_CACHE) {
        cache_begin(1);
    }
    wide_draw = presentation.wide && !render_enabled();
    wide_anchor = WIDE_MIDDLE;
    begin_display();
    draw_frame();
    end_display();
    if (wide_draw) {
        njSetAspect(1, 1);
    }
    port_restore_cone();
    wide_anchor = WIDE_MIDDLE;
    wide_draw = 0;
    if (presentation.page == READOUT_CACHE) {
        cache_end(1);
    }
    draw_time = syTmrGetCount() - start;
    if (presentation.page == READOUT_TASKS) {
        meter_lists();
    }
    if (presentation.page || notice_ticks) {
        readout_draw(presentation.page, notice_ticks ? notice : 0,
                     meter_sample());
    }
    presentation.pictures++;
}

/* a picture's times, in syTmrGetCount counts. cpu runs from the last flip's
 * return to this picture's flip. the flip sends the tile accelerator the
 * lists left, and ta is the last such transfer's time. the PowerVR renders
 * the previous picture meanwhile, and render is the last render's time */
typedef struct {
    unsigned cpu, ta, render;
} PictureCost;

static PictureCost finish_picture(void)
{
    PictureCost cost = {_nj_wait_vsync_in_ - picture_start,
                        kmiIntStatisticData.ta_time,
                        kmiIntStatisticData.render_time};
    if (presentation.page) {
        unsigned flip = _nj_wait_vsync_out_ - _nj_wait_vsync_in_;
        meter_picture(draw_time, cost.cpu + cost.ta, cost.ta, cost.render,
                      flip > cost.ta ? flip - cost.ta : 0);
    }
    picture_start = _nj_wait_vsync_out_;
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

/* the least square of a unit direction's horizontal part that gives a
 * heading */
#define MIN_HEADING_SQUARE 1e-6F

static const char *camera_hold(PlayerView *view, Camera *last)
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
    /* a midpoint camera looking straight up or down gives stage culling no
     * heading, so the tick holds */
    Vec3 dir = port_halfway(last->direction, view->current.direction);
    port_unit(&dir);
    return dir.x * dir.x + dir.z * dir.z < MIN_HEADING_SQUARE
               ? "VERTICAL CAMERA"
               : 0;
}

static PictureCost draw_midpoint(PlayerView *view, const Camera *last)
{
    Camera now = view->current;
    /* _rnext is rand's state. draw_midpoint puts it back after the draw. so
     * the midpoint picture leaves the game's random numbers as they were */
    unsigned seed = _rnext;
    /* the midpoint picture's draw can move camera_area and camera_cell. a
     * camera whose target lies in no cell leaves them as it finds them. so
     * draw_midpoint puts them back, or the final picture could keep the
     * midpoint's */
    int area = camera_area, cell = camera_cell;
    /* create_command records nothing while queue_tail is null. so the
     * midpoint picture's draw adds no command to the tick's history */
    Command **tail = queue_tail;
    queue_tail = 0;
    port_midpoint();
    view->current.position = port_halfway(last->position, now.position);
    view->current.direction = port_halfway(last->direction, now.direction);
    port_unit(&view->current.direction);
    view->current.roll = port_half_angle(last->roll, now.roll);
    view->current.angle = (last->angle + now.angle) / 2;
    drawing_midpoint = 1;
    draw_picture();
    drawing_midpoint = 0;
    njRenderStart();
    njFlipFrameBuffer();
    PictureCost cost = finish_picture();
    queue_tail = tail;
    _rnext = seed;
    camera_area = area;
    camera_cell = cell;
    if (tasks[TASK_CAMERA] == (Task *)view && !task_used[TASK_CAMERA]) {
        view->current = now;
    }
    port_restore();
    return cost;
}

/* the vertical blanks a tick takes. a split tick flips after each one */
#define TICK_BLANKS 2

enum {
    /* a warm-up picture is the final picture of a tick that nothing held but
     * that didn't split. a tick can split once WARMUP_TICKS warm-up pictures
     * in a row have each fit in a blank */
    WARMUP_TICKS = 3,
    /* the splits over which finish_split counts the late ones */
    SPLIT_WINDOW = GAME_TICKS_PER_SECOND,
    /* a hold's first length and its longest, in ticks */
    FIRST_HOLD_TICKS = (GAME_TICKS_PER_SECOND + 1) / 2,
    MAX_HOLD_TICKS = 8 * FIRST_HOLD_TICKS
};

/* warmup counts the warm-up pictures in a row that fit. late_mask has a bit
 * for each of the last SPLIT_WINDOW splits, set if it was late. on_time
 * counts the splits on time in a row. next_hold is the next hold's length,
 * and hold_cause is why the last one began */
static struct {
    unsigned warmup, late_mask, on_time, next_hold;
    const char *hold_cause;
} pace = {.next_hold = FIRST_HOLD_TICKS};

static const char *over_budget(PictureCost cost)
{
    int gpu = cost.render >= BLANK_COUNTS;
    if (cost.cpu >= BLANK_COUNTS) {
        return gpu ? "CPU + GPU" : "CPU";
    }
    if (cost.cpu + cost.ta >= BLANK_COUNTS) {
        return gpu ? "CPU + TA + GPU" : "CPU + TA";
    }
    return gpu ? "GPU RENDER" : 0;
}

/* count a split tick as late or on time. blanks counts the vertical blanks
 * from its start through main's flip of its final picture. more than
 * TICK_BLANKS is late */
static void finish_split(unsigned blanks, PictureCost midpoint,
                         PictureCost final)
{
    unsigned late = blanks > TICK_BLANKS;
    presentation.late += late;
    pace.late_mask = (pace.late_mask << 1 | late) & ((1U << SPLIT_WINDOW) - 1);
    if (!late) {
        /* SPLIT_WINDOW splits on time in a row put the next hold back to
         * FIRST_HOLD_TICKS */
        if (++pace.on_time == SPLIT_WINDOW) {
            pace.next_hold = FIRST_HOLD_TICKS;
        }
        return;
    }
    pace.on_time = 0;
    /* a late split with two others among the last SPLIT_WINDOW starts a hold
     * of next_hold ticks. each hold doubles the next one, up to
     * MAX_HOLD_TICKS */
    unsigned earlier = pace.late_mask >> 1;
    if (earlier & (earlier - 1)) {
        pace.hold_cause = over_budget(midpoint);
        if (!pace.hold_cause) {
            pace.hold_cause = over_budget(final);
        }
        if (!pace.hold_cause) {
            pace.hold_cause = "MISSED VBLANK";
        }
        presentation.hold_ticks = pace.next_hold;
        if (pace.next_hold < MAX_HOLD_TICKS) {
            pace.next_hold *= 2;
        }
        pace.warmup = pace.late_mask = 0;
    }
}

int port_frame(void)
{
    /* what main flips after port_frame returns. WARMUP is a warm-up picture,
     * and FINAL any other final picture */
    enum { NO_PICTURE, FINAL, WARMUP };
    /* wait is the vertical blanks each flip waits for: 1 when the tick
     * splits, else TICK_BLANKS. pending is what main flips next, which the
     * next call measures */
    static int wait, pending;
    static unsigned last_blank;
    static PictureCost midpoint_cost;
    unsigned now = syTmrGetCount();
    unsigned blank = kmiIntStatisticData.blanks;
    const char *budget = 0;
    if (capture_pending) {
        /* main's flip returned without waiting, so capture_on_wait never ran.
         * captured_on_wait stays 0. a tick that can split captures before
         * the update */
        kmSetWaitVsyncCallback(0, 0);
        capture_pending = 0;
    }
    if (presentation.hold_ticks) {
        --presentation.hold_ticks;
    }
    if (pending) {
        PictureCost cost = finish_picture();
        if (wait == 1) {
            finish_split(blank - last_blank, midpoint_cost, cost);
        } else if (pending == WARMUP) {
            budget = over_budget(cost);
            pace.warmup = budget ? 0 : pace.warmup + 1;
        }
    } else {
        picture_start = now;
    }
    last_blank = blank;
    update_peripherals();
    port_controls();
    meter_begin(now, kmiIntStatisticData.shown);

    int ready = pace.warmup >= WARMUP_TICKS;
    const char *hold = !presentation.smooth      ? "FIXED"
                       : presentation.hold_ticks ? pace.hold_cause
                                                 : view_hold();
    PlayerView *view = (PlayerView *)camera_task;
    Camera last;
    if (!hold) {
        last = view->current;
        if (ready && !captured_on_wait) {
            port_capture();
        }
    }
    captured_on_wait = 0;
    unsigned start = syTmrGetCount();
    if (presentation.page == READOUT_CACHE) {
        cache_begin(0);
    }
    update_game();
    if (presentation.page == READOUT_CACHE) {
        cache_end(0);
    }
    unsigned update = syTmrGetCount() - start;
    ++presentation.ticks;
    if (!hold) {
        hold = camera_hold(view, &last);
    }
    int live = !hold;
    if (!live && !presentation.hold_ticks) {
        pace.warmup = pace.on_time = pace.late_mask = 0;
        pace.next_hold = FIRST_HOLD_TICKS;
    } else if (live && syTmrGetCount() - picture_start >= BLANK_COUNTS) {
        hold = "UPDATE";
        pace.warmup = 0;
    }
    int split = ready && !hold;
    if (presentation.page) {
        meter_step(update, hold ? hold : budget, split);
    }
    if (wait != (split ? 1 : TICK_BLANKS)) {
        wait = split ? 1 : TICK_BLANKS;
        njSetWaitVsyncCount(wait);
    }
    if (split) {
        midpoint_cost = draw_midpoint(view, &last);
    }
    pending = NO_PICTURE;
    if (display_enabled) {
        draw_picture();
        pending = live && !split ? WARMUP : FINAL;
        if (split) {
            capture_pending = 1;
            kmSetWaitVsyncCallback(capture_on_wait, 0);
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
