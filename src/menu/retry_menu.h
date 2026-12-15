#ifndef JGR_RETRY_MENU_H
#define JGR_RETRY_MENU_H

#include "draw/sprites.h"
#include "task/task.h"

enum {
    RETRY_START,
    RETRY_WAIT,
    RETRY_FADE_IN,
    RETRY_CHOOSE,
    RETRY_FADE_OUT,
    RETRY_LEAVE
};

/* RetryMenu's choice. the choice beside RETRY_RESTART is RETRY_GARAGE, or
 * RETRY_TITLE in the intro, where get_stage_id() is PROGRESS_INTRO */
enum { RETRY_GARAGE, RETRY_RESTART, RETRY_TITLE };

/* RetryMenu's mode, how the run ended. draw_retry_title picks its heading
 * by it */
enum { RETRY_STAGE_FAILED, RETRY_TIME_UP };

typedef struct {
    Task task;
    int state;
    unsigned char alpha;
    int choice;
    /* a count of draws, and in RETRY_WAIT of ticks too. entering
     * RETRY_FADE_IN or RETRY_CHOOSE starts it again from 0 */
    int timer;
    Task *bars;
    /* while selectable is set, the labels draw and the stick moves the
     * choice. init_retry_menu sets it, so the choice starts at RETRY_RESTART */
    int mode, selectable;
} RetryMenu;

/* delete the route marker, then create a retry menu of mode under parent
 * and return it. where a retry menu already exists, it creates none and
 * returns 0 */
Task *create_retry_menu(Task *parent, int mode);
void init_retry_menu(RetryMenu *menu);
void update_retry_menu(RetryMenu *menu);
void draw_retry_menu(RetryMenu *menu);
/* the heading over the choices, picked by mode and the play state. its
 * motion plays once from frame 0, then the model stands still */
void draw_retry_title(int frame, int mode);
/* both labels play their enter motions from frame 0. once frame reaches the
 * length of the restart label's enter motion, both play their loop motions.
 * the selected label always plays. the other stands still while frame is at
 * or past the length of the motion it would play. the image reads a
 * motion's frame count before testing it for null. every motion must be
 * loaded, with a nonzero count */
void draw_retry_choice(int frame, int choice);
void destroy_retry_menu(RetryMenu *menu);

extern SpriteList *retry_background, *retry_label;

#endif
