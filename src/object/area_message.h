#ifndef JGR_AREA_MESSAGE_H
#define JGR_AREA_MESSAGE_H

#include "draw/sprites.h"
#include "task/task.h"

typedef struct {
    Task task;
    int state;
    unsigned flags;
    float x, y, text_x, text_y;
    int hold_ticks, alert_ticks;
    char text[256];
    int width, track, visible;
} AreaMessage;

/* the callbacks of the TASK_AREA_MESSAGE task. a message blinks its alert
 * for a second. it then starts its voice track and scrolls its caption in
 * from the right. a caption that doesn't repeat holds for 60 ticks once it
 * stops, then hides */
void update_area_message(Task *);
void draw_area_message(Task *);
void init_area_message(Task *);
void destroy_area_message(Task *);

/* show text, and play the localized voice track numbered track. a track of
 * -1 stops the voice. text must not be null, and must fit in 256 bytes with
 * its terminator. task may be null, here and in the calls below */
void set_area_message(Task *task, int track, const char *text);
/* set_area_message, but only when lang is the game's language */
void area_message(Task *task, int track, const char *text, int lang);
/* area_message, with the caption scrolling round until clear_area_message.
 * the original's set_area_message keeps the repeat, so a later message
 * repeats as well */
void hold_area_message(Task *task, int track, const char *text, int lang);
void clear_area_message(Task *task);

/* init_area_message positions all six lists. only panel, border and alert
 * are ever drawn */
extern SpriteList *area_message_frame_a, *area_message_panel,
    *area_message_border;
extern SpriteList *area_message_alert, *area_message_border_alt,
    *area_message_alert_alt;

#endif
