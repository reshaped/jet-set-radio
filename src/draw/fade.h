#ifndef JGR_DRAW_FADE_H
#define JGR_DRAW_FADE_H

#include "task/task.h"

enum { FADE_IDLE, FADE_RUNNING };

typedef struct {
    Task task;
    int state;
    /* each fade stores its color, and nothing reads it: the quad is black */
    unsigned color;
    /* the quad's alpha from 0 to 1, and what each tick adds to it */
    float opacity, step;
    /* 1 from when a cover starts or cover_screen runs until a reveal ends or
     * uncover_screen runs. init_fade_task sets it to 0 */
    unsigned char visible;
} FadeTask;

#if defined(NONMATCHING) && !defined(__sh__)
enum { FADE_TASK_SIZE = sizeof(FadeTask) };
#else
enum { FADE_TASK_SIZE = 128 };
#endif
#ifdef NONMATCHING
_Static_assert(sizeof(FadeTask) <= FADE_TASK_SIZE,
               "FadeTask exceeds FADE_TASK_SIZE");
#endif

/* the task's callbacks. a fade ends on the tick its opacity passes 0 or 1,
 * where the opacity then stays. the quad is 640 by 480 */
void init_fade_task(Task *task);
void update_fade_task(Task *task);
void draw_fade_task(Task *task);
void destroy_fade_task(Task *task);

/* the one fade task, made under parent if there is none. a task that exists
 * keeps the parent it has */
FadeTask *ensure_fade(Task *parent);
/* delete the fade task, if there is one */
void clear_fade(void);
/* the opacity a fade gains or loses in a thirtieth of a second, which
 * MOTION_STEP scales to a tick. full opacity is one */
#define SCREEN_FADE_STEP 0.04F
/* start a fade, on a task made under TASK_SCENE if there is none. a positive
 * step covers the screen from an opacity of 0. a negative step reveals it
 * from 1. a step of 0 holds the opacity at 0 and never ends. color has no
 * effect */
void fade_screen(unsigned color, float step);
/* 1 while a fade runs and 0 once it ends. it makes the task as fade_screen
 * does */
int fade_active(void);
/* set the opacity and visible to 1, or both to 0, at once. a running fade
 * goes on from there */
void cover_screen(void);
void uncover_screen(void);

/* fade_screen and fade_active for a caller that holds the task */
void begin_fade(FadeTask *fade, unsigned color, float step);
int get_fade_state(FadeTask *fade);

/* the script's display commands. high and low are packed ARGB bounds, and the
 * frame's colors are clamped between them until the fade. the fade moves both
 * to the full range in frames * MOTION_STEP ticks, then turns the clamp off.
 * frames of 0 divides by zero in the original */
void script_set_display_clamp(int high, int low);
void script_fade_display_clamp(int frames);
/* add a packed ARGB color over the whole screen until the clamp's fade ends.
 * each tick of the fade lowers the color's alpha toward 0 */
void script_set_display_overlay(int color);
/* reveal the screen, and cover it, by fade_screen at SCREEN_FADE_STEP *
 * MOTION_STEP a tick */
void script_fade_from_black(void);
void script_fade_to_black(void);

#endif
