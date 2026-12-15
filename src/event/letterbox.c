#include "timing.h"
#include "draw/ninja_state.h"
#include "draw/sprites.h"
#include "draw/render.h"
#include "motion/angles.h"
#include "ninja_memory.h"
#include "event/letterbox.h"
#include "task/scene.h"

enum LetterboxState {
    BARS_INIT = 0,
    BARS_HIDDEN = 1,
    BARS_SHOWING = 2,
    BARS_VISIBLE = 3,
    BARS_HIDING = 4,
    BARS_UNUSED = 5
};

typedef struct {
    Task task;
    int state;
    Bar top, bottom;
    int step, angle;
    int reserved[2];
} Letterbox;

void init_letterbox(Task *task);
void update_letterbox(Letterbox *bars);
void draw_letterbox(Letterbox *bars);
void destroy_letterbox(Task *task);

#define BAR_DEPTH -2

void destroy_character_select(Task *task)
{
    Bar top, bottom;

    if (find_task(TASK_LETTERBOX)) {
        get_letterbox_bar(&top, LETTERBOX_TOP);
        get_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
        top.depth = bottom.depth = BAR_DEPTH;
        set_letterbox_bar(&top, LETTERBOX_TOP);
        set_letterbox_bar(&bottom, LETTERBOX_BOTTOM);
    }
}

#pragma opt_common_subs off

static inline Task *open_letterbox(void)
{
    Task *task = find_task(TASK_LETTERBOX);
    if (task) {
        return task;
    }
    return create_task(find_task(TASK_SCENE), (TaskCallback)update_letterbox,
                       (TaskCallback)draw_letterbox, init_letterbox,
                       destroy_letterbox, sizeof(Letterbox), TASK_LETTERBOX,
                       TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
}

Task *ensure_menu_letterbox(Task *parent)
{
    return open_letterbox();
}

void show_menu_letterbox(Task *bars, float duration_seconds)
{
    show_letterbox(duration_seconds);
}

void hide_menu_letterbox(Task *bars, float duration_seconds)
{
    hide_letterbox(duration_seconds);
}

void set_menu_letterbox_depth(Task *bars, float depth)
{
    set_letterbox_depth(LETTERBOX_BOTH, depth);
}

Task *ensure_letterbox(Task *parent)
{
    return open_letterbox();
}

#pragma opt_common_subs on

static inline Letterbox *get_letterbox(void)
{
    Letterbox *bars = (Letterbox *)find_task(TASK_LETTERBOX);
    if (!bars) {
        bars = (Letterbox *)ensure_letterbox(find_task(TASK_SCENE));
    }
    return bars;
}

#define QUARTER_TURN_DEGREES 90.0F
#define UNITS_PER_TURN 65536.0F

void show_letterbox(float duration_seconds)
{
    Letterbox *bars = get_letterbox();
#ifdef NONMATCHING
    if (duration_seconds <= 0.0F) {
        bars->step = ANGLE_QUARTER_TURN;
    } else {
        float step = QUARTER_TURN_DEGREES / duration_seconds /
                     GAME_TICKS_PER_SECOND * UNITS_PER_TURN / DEGREES_PER_TURN;
        bars->step =
            step >= ANGLE_QUARTER_TURN ? ANGLE_QUARTER_TURN : (int)step;
    }
#else
    bars->step = QUARTER_TURN_DEGREES / duration_seconds /
                 GAME_TICKS_PER_SECOND * UNITS_PER_TURN / DEGREES_PER_TURN;
#endif
    bars->state = BARS_SHOWING;
}

void hide_letterbox(float duration_seconds)
{
    Letterbox *bars = get_letterbox();
#ifdef NONMATCHING
    if (duration_seconds <= 0.0F) {
        bars->step = ANGLE_QUARTER_TURN;
    } else {
        float step = QUARTER_TURN_DEGREES / duration_seconds /
                     GAME_TICKS_PER_SECOND * UNITS_PER_TURN / DEGREES_PER_TURN;
        bars->step =
            step >= ANGLE_QUARTER_TURN ? ANGLE_QUARTER_TURN : (int)step;
    }
#else
    bars->step = QUARTER_TURN_DEGREES / duration_seconds /
                 GAME_TICKS_PER_SECOND * UNITS_PER_TURN / DEGREES_PER_TURN;
#endif
    bars->state = BARS_HIDING;
}

void set_letterbox_depth(int target, float depth)
{
    Letterbox *bars = get_letterbox();
    if (target == LETTERBOX_TOP) {
        bars->top.depth = depth;
    } else if (target == LETTERBOX_BOTTOM) {
        bars->bottom.depth = depth;
    } else if (target == LETTERBOX_BOTH) {
        bars->top.depth = depth;
        bars->bottom.depth = depth;
    }
}

void set_letterbox_color(unsigned color, int target)
{
    Letterbox *bars = get_letterbox();
    if (target == LETTERBOX_TOP) {
        bars->top.color = color;
    } else if (target == LETTERBOX_BOTTOM) {
        bars->bottom.color = color;
    } else if (target == LETTERBOX_BOTH) {
        bars->top.color = color;
        bars->bottom.color = color;
    }
}

void get_letterbox_bar(Bar *dest, int target)
{
    Letterbox *bars = get_letterbox();
    if (target == LETTERBOX_TOP) {
        njMemCopy(dest, &bars->top, sizeof(Bar));
    } else {
        njMemCopy(dest, &bars->bottom, sizeof(Bar));
    }
}

void set_letterbox_bar(Bar *src, int target)
{
    Letterbox *bars = get_letterbox();
    if (target == LETTERBOX_TOP) {
        njMemCopy(&bars->top, src, sizeof(Bar));
    } else {
        njMemCopy(&bars->bottom, src, sizeof(Bar));
    }
}

#define TOP_BAR_HEIGHT 70
#define BOTTOM_BAR_HEIGHT 90
#define BAR_COLOR 0xff000000

void init_letterbox(Task *task)
{
    Letterbox *bars = (Letterbox *)task;
    bars->state = BARS_INIT;
    bars->step = 0;
    bars->angle = 0;
    bars->top.height = 0;
    bars->top.limit = TOP_BAR_HEIGHT;
    bars->top.depth = BAR_DEPTH;
    bars->top.color = BAR_COLOR;
    bars->bottom.height = 0;
    bars->bottom.limit = BOTTOM_BAR_HEIGHT;
    bars->bottom.depth = BAR_DEPTH;
    bars->bottom.color = BAR_COLOR;
}

void update_letterbox(Letterbox *bars)
{
    switch (bars->state) {
    case BARS_INIT:
        bars->state = BARS_HIDDEN;
        break;
    case BARS_HIDDEN:
        break;
    case BARS_SHOWING:
        bars->angle += bars->step;
        bars->top.height = bars->top.limit * njSin(bars->angle);
        bars->bottom.height = bars->bottom.limit * njSin(bars->angle);
        if (bars->angle >= ANGLE_QUARTER_TURN) {
            bars->angle = ANGLE_QUARTER_TURN;
            bars->top.height = bars->top.limit;
            bars->bottom.height = bars->bottom.limit;
            bars->state = BARS_VISIBLE;
        }
        break;
    case BARS_VISIBLE:
        break;
    case BARS_HIDING:
        bars->angle -= bars->step;
        bars->top.height = bars->top.limit * njSin(bars->angle);
        bars->bottom.height = bars->bottom.limit * njSin(bars->angle);
        if (bars->angle <= 0) {
            bars->angle = 0;
            bars->top.height = 0;
            bars->bottom.height = 0;
            bars->state = BARS_HIDDEN;
        }
        break;
    case BARS_UNUSED:
        break;
    }
}

#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

void draw_letterbox(Letterbox *bars)
{
    PolygonVertex vertices[4];
    if (bars->state == BARS_HIDDEN) {
        return;
    }
    njControl3D(0);
    njColorClampMode(0);

    vertices[0].x = 0;
    vertices[0].y = 0;
    vertices[0].z = -1.0F / bars->top.depth;
    vertices[0].col = bars->top.color;
    vertices[1].x = 0;
    vertices[1].y = bars->top.height;
    vertices[1].z = -1.0F / bars->top.depth;
    vertices[1].col = bars->top.color;
    vertices[2].x = SCREEN_WIDTH;
    vertices[2].y = 0;
    vertices[2].z = -1.0F / bars->top.depth;
    vertices[2].col = bars->top.color;
    vertices[3].x = SCREEN_WIDTH;
    vertices[3].y = bars->top.height;
    vertices[3].z = -1.0F / bars->top.depth;
    vertices[3].col = bars->top.color;
    njDrawPolygon(vertices, 4, 0);

    vertices[0].x = 0;
    vertices[0].y = SCREEN_HEIGHT - bars->bottom.height;
    vertices[0].z = -1.0F / bars->bottom.depth;
    vertices[0].col = bars->bottom.color;
    vertices[1].x = 0;
    vertices[1].y = SCREEN_HEIGHT;
    vertices[1].z = -1.0F / bars->bottom.depth;
    vertices[1].col = bars->bottom.color;
    vertices[2].x = SCREEN_WIDTH;
    vertices[2].y = SCREEN_HEIGHT - bars->bottom.height;
    vertices[2].z = -1.0F / bars->bottom.depth;
    vertices[2].col = bars->bottom.color;
    vertices[3].x = SCREEN_WIDTH;
    vertices[3].y = SCREEN_HEIGHT;
    vertices[3].z = -1.0F / bars->bottom.depth;
    vertices[3].col = bars->bottom.color;
    njDrawPolygon(vertices, 4, 0);
    njColorClampMode(1);
}

void destroy_letterbox(Task *task)
{
}
