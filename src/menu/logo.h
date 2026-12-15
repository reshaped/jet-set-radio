#ifndef JGR_LOGO_H
#define JGR_LOGO_H

#include "task/task.h"
#include "draw/sprites.h"

enum {
    LOGO_START,
    LOGO_FADE_IN,
    LOGO_HOLD,
    LOGO_BEGIN_FADE_OUT,
    LOGO_FADE_OUT,
    LOGO_FINISH
};

/* opacity and visible are a black cover's, drawn over the logo while
 * visible is set. LogoPages' fields of those names are the same */
typedef struct {
    Task task;
    int state, reserved, timer, angle;
    float opacity, step;
    int fade_reserved, visible;
} LogoTask;

/* the TASK_CAMERA task, whose fields past camera_state update_logo sets to
 * the cover's each tick */
typedef struct {
    Task task;
    int camera_state[17];
    int fade_reserved, visible;
    float opacity;
} LogoTarget;

typedef struct {
    Task task;
    int state, reserved, timer, angle;
} OpeningLogo;

typedef struct {
    Task task;
    int state, timer;
    float opacity, step;
    int fade_reserved, visible;
    unsigned page;
} LogoPages;

enum { LOGO_PAGE_COUNT = 4 };

typedef struct {
    SpriteList *list[LOGO_PAGE_COUNT];
} LogoPageSet;

/* page i draws texture i of segalogo_01_set_000 */
extern LogoPageSet logo_pages;
extern SpriteList opening_sprites;

void update_logo(Task *base);
void draw_logo(Task *base);

void update_opening_logo(Task *task);
void draw_opening_logo(Task *task);
#ifdef NONMATCHING
/* only the port's opening logo task has a destroy callback, which frees the
 * SH4ZAM splash */
void destroy_opening_logo(Task *task);
#endif
/* the logo pages task fades through logo_pages in turn, then deletes itself.
 * A skips to the next page */
void init_logo_pages(Task *task);
void update_logo_pages(Task *task);
void draw_logo_pages(Task *task);

#endif
