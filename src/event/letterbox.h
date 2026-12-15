#ifndef JGR_LETTERBOX_H
#define JGR_LETTERBOX_H

#include "task/task.h"

enum LetterboxTarget { LETTERBOX_TOP, LETTERBOX_BOTTOM, LETTERBOX_BOTH };

/* one bar. height is how far it reaches into the 640x480 screen now, in
 * pixels. limit is its height when shown. its z is -1 / depth, and color is
 * ARGB */
typedef struct {
    float height, limit, depth;
    unsigned color;
} Bar;

/* the bars of event scripts. show_bars_at_once and hide_bars_at_once take one
 * tick, and the _in_frames forms take frames 30 Hz frames */
void create_script_bars(void);
void clear_script_bars(void);
void show_bars_in_half_second(void);
void show_bars_at_once(void);
void show_bars_in_frames(float frames);
void hide_bars_in_half_second(void);
void hide_bars_at_once(void);
void hide_bars_in_frames(float frames);

/* return the bars' task, and create it if there is none. both ignore
 * parent: new bars are a child of TASK_SCENE, or of the root without it */
Task *ensure_letterbox(Task *parent);
Task *ensure_menu_letterbox(Task *parent);
/* the menu forms ignore bars. set_menu_letterbox_depth sets both bars */
void set_menu_letterbox_depth(Task *bars, float depth);
void show_menu_letterbox(Task *bars, float duration_seconds);
void hide_menu_letterbox(Task *bars, float duration_seconds);
/* show or hide both bars over duration_seconds, which must be above 0. a
 * bar's height is limit times the sine of an angle both bars share. the
 * angle turns a quarter turn over the duration. show_letterbox through
 * set_letterbox_bar create the bars if there are none */
void show_letterbox(float duration_seconds);
void hide_letterbox(float duration_seconds);
/* target may be LETTERBOX_BOTH. any value outside LetterboxTarget does
 * nothing */
void set_letterbox_color(unsigned color, int target);
void set_letterbox_depth(int target, float depth);
/* copy one bar out or in. any target but LETTERBOX_TOP, even LETTERBOX_BOTH,
 * means the bottom bar */
void get_letterbox_bar(Bar *dest, int target);
void set_letterbox_bar(Bar *src, int target);

#endif
