#include "stages/stage_time.h"
#include "sound/stream.h"
#include "menu/menu_render.h"
#include "player/player.h"
#include "hud/hud_meters.h"
#include "hud/digits.h"
#ifdef NONMATCHING
#include "midpoint.h"
#include "wide.h"
#endif
#include "hud/meter_assets.h"

enum {
    TIMER_SETUP = 0,
    TIMER_RUNNING = 1,
    TIMER_HOLD = 3,
    COUNTDOWN_NO_MODEL = -1,
    COUNTDOWN_AGE_3 = 12,
    COUNTDOWN_END_3 = 30,
    COUNTDOWN_AGE_2 = 38,
    COUNTDOWN_END_2 = 56,
    COUNTDOWN_AGE_1 = 64,
    COUNTDOWN_END_1 = 82,
    COUNTDOWN_AGE_GO = 90,
    STREAM_COUNTDOWN_3 = 181,
    STREAM_COUNTDOWN_2 = 182,
    STREAM_COUNTDOWN_1 = 180,
    STREAM_COUNTDOWN_GO = 179
};

#define COUNTDOWN_MODEL_Z (-2)
#define COUNTDOWN_MODEL_SCALE 0.035F

void init_hud_timer(HudTimer *timer);
void update_hud_timer(HudTimer *timer);
void destroy_hud_timer(HudTimer *timer);
void draw_countdown_model(HudTimer *timer, int index);

#ifdef NONMATCHING
static void init_hud_timer_cb(Task *task)
{
    init_hud_timer((HudTimer *)task);
}
static void update_hud_timer_cb(Task *task)
{
    update_hud_timer((HudTimer *)task);
}
static void draw_hud_timer_cb(Task *task)
{
    draw_hud_timer((HudTimer *)task);
}
static void destroy_hud_timer_cb(Task *task)
{
    destroy_hud_timer((HudTimer *)task);
}

int hud_timer_countdown_active(void)
{
    const Task *task = find_task(TASK_HUD_TIMER);
    if (task && task->draw == draw_hud_timer_cb) {
        const HudTimer *timer = (const HudTimer *)task;
        return timer->countdown && timer->age < HUD_COUNTDOWN_END;
    }
    return 0;
}
#endif

HudTimer *create_hud_timer(Task *parent, int mode)
{
    HudTimer *timer = (HudTimer *)find_task(TASK_HUD_TIMER);
    if (timer) {
        return timer;
    }
#ifdef NONMATCHING
    if (mode < 0 || mode >= TIMER_MODE_COUNT) {
        mode = TIMER_STAGE;
    }
    timer = (HudTimer *)create_task(
        parent, update_hud_timer_cb, draw_hud_timer_cb, init_hud_timer_cb,
        destroy_hud_timer_cb, sizeof(HudTimer), TASK_HUD_TIMER, 0);
#else
    timer = (HudTimer *)create_task(
        parent, (TaskCallback)update_hud_timer, (TaskCallback)draw_hud_timer,
        (TaskCallback)init_hud_timer, (TaskCallback)destroy_hud_timer,
        sizeof(HudTimer), TASK_HUD_TIMER, 0);
#endif
    timer->mode = mode;
    return timer;
}

void init_hud_timer(HudTimer *timer)
{
    int state = get_play_state();
    timer->state = TIMER_SETUP;
    timer->age = 0;
    if (state == PLAY_RACE || state == PLAY_JET_GRAFFITI ||
        state == PLAY_JET_TECHNIQUE || state == PLAY_JET_CRUSH) {
        timer->countdown = 1;
    } else {
        timer->countdown = 0;
    }
}

static inline Vec3 *timer_position(int mode)
{
#ifdef NONMATCHING
    if (mode < 0 || mode >= TIMER_MODE_COUNT) {
        mode = TIMER_STAGE;
    }
    return &timer_positions[mode];
#else
    return (Vec3 *)((char *)timer_positions +
                    ((mode << 1) + (unsigned)mode) * 4);
#endif
}

void update_hud_timer(HudTimer *timer)
{
    switch (timer->state) {
    case TIMER_SETUP:
        timer->ticks = timer->initial_ticks = get_stage_timer();
        if (timer->mode != TIMER_STAGE) {
            timer->countdown = 0;
        }
        timer->position = timer_position(timer->mode);
        timer->state = TIMER_RUNNING;
        break;
    case TIMER_RUNNING:
        timer->position = timer_position(timer->mode);
        if (timer->mode == TIMER_STAGE) {
            timer->ticks = get_stage_timer();
        }
        if (timer->ticks < 0) {
            timer->ticks = 0;
        }
        break;
    case TIMER_HOLD:
        break;
    }
    timer->age++;
}

void draw_hud_timer(HudTimer *timer)
{
    int index = COUNTDOWN_NO_MODEL;
    Player *player;
#ifdef NONMATCHING
    /* the port's midpoint picture starts no sound and changes no state */
    int is_midpoint = port_is_midpoint();
    float saved_anchor;
#endif

    if (stage_flags() & STAGE_HIDE_TIMER_HUD) {
        return;
    }
    if (timer->countdown) {
        if (timer->age == COUNTDOWN_AGE_3) {
            index = COUNTDOWN_THREE;
#ifdef NONMATCHING
            if (!is_midpoint)
#endif
                select_fixed_stream_track(STREAM_COUNTDOWN_3);
        } else if (timer->age > COUNTDOWN_AGE_3 &&
                   timer->age < COUNTDOWN_END_3) {
            index = COUNTDOWN_THREE;
        } else if (timer->age == COUNTDOWN_AGE_2) {
            index = COUNTDOWN_TWO;
#ifdef NONMATCHING
            if (!is_midpoint)
#endif
                select_fixed_stream_track(STREAM_COUNTDOWN_2);
        } else if (timer->age >= COUNTDOWN_AGE_2 &&
                   timer->age < COUNTDOWN_END_2) {
            index = COUNTDOWN_TWO;
        } else if (timer->age == COUNTDOWN_AGE_1) {
            index = COUNTDOWN_ONE;
#ifdef NONMATCHING
            if (!is_midpoint)
#endif
                select_fixed_stream_track(STREAM_COUNTDOWN_1);
        } else if (timer->age >= COUNTDOWN_AGE_1 &&
                   timer->age < COUNTDOWN_END_1) {
            index = COUNTDOWN_ONE;
        } else if (timer->age == COUNTDOWN_AGE_GO) {
            index = COUNTDOWN_GO;
#ifdef NONMATCHING
            if (!is_midpoint)
#endif
                select_fixed_stream_track(STREAM_COUNTDOWN_GO);
        } else if (timer->age >= COUNTDOWN_AGE_GO &&
                   timer->age < HUD_COUNTDOWN_END) {
            index = COUNTDOWN_GO;
        } else if (timer->age >= HUD_COUNTDOWN_END) {
#ifdef NONMATCHING
            if (!is_midpoint)
#endif
                timer->playing = 0;
        }
#ifdef NONMATCHING
        if (!is_midpoint) {
            if (timer->previous_countdown_index != index) {
                timer->elapsed = 0;
            } else {
                timer->elapsed++;
            }
            timer->previous_countdown_index = index;
        }
#else
        if (timer->previous_countdown_index != index) {
            timer->elapsed = 0;
        } else {
            timer->elapsed++;
        }
        timer->previous_countdown_index = index;
#endif
        if (index != (long)COUNTDOWN_NO_MODEL) {
            draw_countdown_model(timer, index);
        }
    }
#ifdef NONMATCHING
    if (!is_midpoint) {
        player = (Player *)find_task(TASK_PLAYER);
        if (player && player->stage_view) {
            set_stage_timer(timer->initial_ticks);
        }
    }
    saved_anchor = wide_anchor;
    wide_anchor =
        (timer->mode != TIMER_RESULTS_CENTER) ? WIDE_RIGHT : WIDE_MIDDLE;
    draw_time_digits(timer->position->x, timer->position->y, timer->position->z,
                     timer->ticks, 1, DIGITS_TIME);
    wide_anchor = saved_anchor;
#else
    player = (Player *)find_task(TASK_PLAYER);
    if (player && player->stage_view) {
        set_stage_timer(timer->initial_ticks);
    }
    draw_time_digits(timer->position->x, timer->position->y, timer->position->z,
                     timer->ticks, 1, DIGITS_TIME);
#endif
}

void destroy_hud_timer(HudTimer *timer)
{
    if (timer->playing && timer->countdown) {
        select_fixed_stream_track(-1);
    }
}

void draw_countdown_model(HudTimer *timer, int index)
{
    View view;
    float saved[4][4];
#ifdef NONMATCHING
    Model **slot = (index >= 0 && index < COUNTDOWN_MODEL_COUNT)
                       ? countdown_models[index]
                       : 0;
#else
    /* the original copies the four model slots, without countdown_models'
     * null end, to the stack and indexes the copy */
    struct CountdownModels {
        Model **slot[COUNTDOWN_MODEL_COUNT];
    };
    struct CountdownModels models = *(struct CountdownModels *)countdown_models;
#endif
    (void)timer;
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    njTranslate(0, 0, 0, COUNTDOWN_MODEL_Z);
    njScale(0, COUNTDOWN_MODEL_SCALE, COUNTDOWN_MODEL_SCALE,
            COUNTDOWN_MODEL_SCALE);
#ifdef NONMATCHING
    if (slot && *slot) {
        njCnkEasyDrawObject(*slot);
    }
#else
    if (*models.slot[index]) {
        njCnkEasyDrawObject(*models.slot[index]);
    }
#endif
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
}
