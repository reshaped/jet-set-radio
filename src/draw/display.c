/* the display task clamps the frame's colors between two bounds a script sets.
 * it then fades the bounds out to the full range and deletes itself. it can
 * also add one color over the scene */
#include "system/display.h"
#include "draw/render.h"
#include "draw/fade.h"
#include "motion/model_depth.h"
#include "draw/sprites.h"
#include "task/scene.h"
#include "timing.h"

enum { TASK_DISPLAY = 2562 };
enum { DISPLAY_OVERLAY = 1 };
enum { CLAMP_START, CLAMP_IDLE, CLAMP_HOLD, CLAMP_FADE, CLAMP_DONE };

typedef union {
    unsigned value;
    struct {
        unsigned char b, g, r, a;
    } channel;
} Argb;

typedef struct {
    float a, r, g, b;
} ClampColor;

typedef struct {
    Task task;
    unsigned state;
    unsigned flags;
    ClampColor high, high_step, low, low_step;
    Argb overlay;
    float alpha_step;
} DisplayTask;

extern unsigned display_high_color_clamp;
extern ScreenBounds display_overlay_bounds;
unsigned display_color_clamp;
int display_clamp_enabled;
#ifdef NONMATCHING
/* the port ends a clamp fade after frames ticks, and sets the bounds to the
 * full range. the bounds reach it themselves in frames * MOTION_STEP ticks.
 * under JGR_PAL50, where MOTION_STEP is 1.2, the port ends each fade early */
static int clamp_ticks_remaining;
#endif

DisplayTask *ensure_display_task(void);
void init_display_task(Task *task);
void destroy_display_task(Task *task);
void update_display_task(Task *task);
void draw_display_task(Task *task);

void begin_display(void)
{
    if (display_clamp_enabled) {
        njSetColorClamp(display_high_color_clamp, display_color_clamp);
        njColorClampMode(1);
    }
}

void end_display(void)
{
    njColorClampMode(0);
}

void set_display_clamp(unsigned high, unsigned low)
{
    DisplayTask *display = ensure_display_task();
#ifdef NONMATCHING
    if (!display) {
        return;
    }
#endif
    if (display) {
        Argb upper, lower;
        upper.value = high;
        display->high.a = upper.channel.a / 255.0F;
        display->high.r = upper.channel.r / 255.0F;
        display->high.g = upper.channel.g / 255.0F;
        display->high.b = upper.channel.b / 255.0F;
        lower.value = low;
        display->low.a = lower.channel.a / 255.0F;
        display->low.r = lower.channel.r / 255.0F;
        display->low.g = lower.channel.g / 255.0F;
        display->low.b = lower.channel.b / 255.0F;
    }
    /* @bug with no scene task there is no display task, and this writes the
     * state through a null pointer. the port returns above */
    display->state = CLAMP_HOLD;
}

/* step each bound to reach the full range in frames * MOTION_STEP ticks. the
 * fade ends on the tick every bound is there. the overlay goes with the task,
 * whatever alpha it has left */
void fade_display_clamp(int frames)
{
    DisplayTask *display = ensure_display_task();
#ifdef NONMATCHING
    if (!display) {
        return;
    }
    /* the port ends the fade at once where frames is 0 or less. the original
     * divides by zero where it is 0 */
    if (frames <= 0) {
        display->high.a = 1;
        display->high.r = 1;
        display->high.g = 1;
        display->high.b = 1;
        display->low.a = 0;
        display->low.r = 0;
        display->low.g = 0;
        display->low.b = 0;
        display_high_color_clamp = 0xffffffffU;
        display_color_clamp = 0;
        display_clamp_enabled = 0;
        clamp_ticks_remaining = 0;
        display->state = CLAMP_DONE;
        return;
    }
    clamp_ticks_remaining = frames;
#endif
    if (display) {
        display->high_step.a = (1 - display->high.a) / (frames * MOTION_STEP);
        display->high_step.r = (1 - display->high.r) / (frames * MOTION_STEP);
        display->high_step.g = (1 - display->high.g) / (frames * MOTION_STEP);
        display->high_step.b = (1 - display->high.b) / (frames * MOTION_STEP);
        display->low_step.a = display->low.a / (frames * MOTION_STEP);
        display->low_step.r = display->low.r / (frames * MOTION_STEP);
        display->low_step.g = display->low.g / (frames * MOTION_STEP);
        display->low_step.b = display->low.b / (frames * MOTION_STEP);
        if (display->flags & DISPLAY_OVERLAY) {
            display->alpha_step =
                (float)display->overlay.channel.a / (frames * MOTION_STEP);
        }
    }
    /* @bug the same null write as set_display_clamp's */
    display->state = CLAMP_FADE;
}

void set_display_overlay(unsigned color)
{
    DisplayTask *display = ensure_display_task();
    if (display) {
        display->flags |= DISPLAY_OVERLAY;
        display->overlay.value = color;
    }
}

#pragma opt_common_subs off
DisplayTask *ensure_display_task(void)
{
    Task *task = find_task(TASK_DISPLAY);
    if (task) {
        return (DisplayTask *)task;
    }
    task = find_task(TASK_SCENE);
    if (!task) {
        task = 0;
    } else {
        task = create_task(task, update_display_task, draw_display_task,
                           init_display_task, destroy_display_task,
                           sizeof(DisplayTask), TASK_DISPLAY, TASK_WHEN_BUSY);
    }
    return (DisplayTask *)task;
}

#pragma opt_common_subs on
void init_display_task(Task *task)
{
    DisplayTask *display = (DisplayTask *)task;
    display->state = CLAMP_START;
    display->flags = 0;
    display->high.a = 1;
    display->high.r = 1;
    display->high.g = 1;
    display->high.b = 1;
    display->high_step.a = 0;
    display->high_step.r = 0;
    display->high_step.g = 0;
    display->high_step.b = 0;
    display->low.a = 0;
    display->low.r = 0;
    display->low.g = 0;
    display->low.b = 0;
    display->low_step.a = 0;
    display->low_step.r = 0;
    display->low_step.g = 0;
    display->low_step.b = 0;
    display_clamp_enabled = 0;
    display->overlay.value = 0;
    display->alpha_step = 0;
}

void destroy_display_task(Task *task)
{
    (void)task;
    display_clamp_enabled = 0;
    njSetColorClamp(0xffffffff, 0);
}

#define PACK(c)                                                                \
    (((unsigned)(int)((c).a * 255.0F) << 24) | ((int)((c).r * 255.0F) << 16) | \
     ((int)((c).g * 255.0F) << 8) | (int)((c).b * 255.0F))
#define RAISE(c)                                                               \
    display->high.c += display->high_step.c;                                   \
    if (display->high.c > 1)                                                   \
    display->high.c = 1
#define LOWER(c)                                                               \
    display->low.c -= display->low_step.c;                                     \
    if (display->low.c < 0)                                                    \
    display->low.c = 0

void update_display_task(Task *task)
{
    DisplayTask *display = (DisplayTask *)task;
    switch (display->state) {
    case CLAMP_START:
        display->state = CLAMP_IDLE;
        break;
    case CLAMP_IDLE:
        display_clamp_enabled = 0;
        break;
    case CLAMP_HOLD:
        display_clamp_enabled = 1;
        display_high_color_clamp = PACK(display->high);
        display_color_clamp = PACK(display->low);
        break;
    case CLAMP_FADE:
        display_clamp_enabled = 1;
        RAISE(a);
        RAISE(r);
        RAISE(g);
        RAISE(b);
        LOWER(a);
        LOWER(r);
        LOWER(g);
        LOWER(b);
        display_high_color_clamp = PACK(display->high);
        display_color_clamp = PACK(display->low);
#ifdef NONMATCHING
        if (clamp_ticks_remaining > 0) {
            --clamp_ticks_remaining;
        }
        if (clamp_ticks_remaining <= 0 ||
            (display->high.a == 1 && display->high.r == 1 &&
             display->high.g == 1 && display->high.b == 1 &&
             display->low.a == 0 && display->low.r == 0 &&
             display->low.g == 0 && display->low.b == 0)) {
            display->high.a = 1;
            display->high.r = 1;
            display->high.g = 1;
            display->high.b = 1;
            display->low.a = 0;
            display->low.r = 0;
            display->low.g = 0;
            display->low.b = 0;
            display_high_color_clamp = 0xffffffffU;
            display_color_clamp = 0;
            display->state = CLAMP_DONE;
        }
#else
        if (display->high.a == 1 && display->high.r == 1 &&
            display->high.g == 1 && display->high.b == 1 &&
            display->low.a == 0 && display->low.r == 0 && display->low.g == 0 &&
            display->low.b == 0) {
            display->state = CLAMP_DONE;
        }
#endif
        if (display->flags & DISPLAY_OVERLAY) {
            float alpha = display->overlay.channel.a - display->alpha_step;
            if (alpha < 0) {
                display->overlay.channel.a = 0;
            } else {
                display->overlay.channel.a = alpha;
            }
        }
        break;
    case CLAMP_DONE:
        display_clamp_enabled = 0;
        delete_task(&display->task);
        break;
    }
}

void draw_display_task(Task *task)
{
    if (((DisplayTask *)task)->flags & DISPLAY_OVERLAY) {
        ScreenBounds bounds = display_overlay_bounds;
        njColorBlendingMode(NJD_DESTINATION_COLOR, NJD_COLOR_BLENDING_ONE);
        draw_screen_bounds(&bounds, -0.5F,
                           ((DisplayTask *)task)->overlay.value);
        njColorBlendingMode(NJD_DESTINATION_COLOR,
                            NJD_COLOR_BLENDING_INVSRCALPHA);
    }
}

void script_set_display_clamp(int high, int low)
{
    set_display_clamp(high, low);
}

void script_fade_display_clamp(int frames)
{
    fade_display_clamp(frames);
}

void script_set_display_overlay(int color)
{
    set_display_overlay(color);
}
