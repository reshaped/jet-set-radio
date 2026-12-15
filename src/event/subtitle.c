#include "timing.h"
#include "ninja_memory.h"
#include "text/text.h"
#include "draw/matrix.h"
#include "game.h"
#include "event/demo_caption.h"
#include "event/script.h"
#include "event/script_actor.h"

typedef struct {
    Task task;
    int state;
    unsigned flags;
    float x, y, depth;
    char text[256];
    float timer;
} Subtitle;

Subtitle *current_subtitle;
Subtitle *create_subtitle(void);
void init_subtitle(Task *task);
void update_subtitle(Task *task);
void draw_subtitle(Task *task);
void destroy_subtitle(Task *task);

#define SUBTITLE(t) ((Subtitle *)(t))

enum { SUBTITLE_PERSISTENT = 1 };

/* show text at (x, y) for frames frames, at 30 a second, when lang is the
 * game's language. a negative count shows it until clear_subtitle. the
 * original copies 255 bytes from text, whatever its length */
void show_subtitle(float x, float y, char *text, int frames, int lang)
{
    Subtitle *subtitle;
    if (language != lang) {
        return;
    }
#ifdef NONMATCHING
    if (!text) {
        return;
    }
#endif
    subtitle = create_subtitle();
    if (subtitle) {
#ifdef NONMATCHING
        /* @bug when a newer subtitle replaces a persistent one, the original
         * leaves the old one on screen, out of clear_subtitle's reach. the
         * port deletes it */
        if (current_subtitle &&
            (current_subtitle->flags & SUBTITLE_PERSISTENT)) {
            delete_task(&current_subtitle->task);
        }
#endif
        current_subtitle = subtitle;
        subtitle->x = x;
        subtitle->y = y;
        subtitle->depth = -0.2F;
#ifdef NONMATCHING
        unsigned i;
        for (i = 0; i < sizeof(subtitle->text) - 1 && text[i]; ++i) {
            subtitle->text[i] = text[i];
        }
        subtitle->text[i] = 0;
#else
        njMemCopy(subtitle->text, text, 255);
#endif
        if (frames < 0) {
            subtitle->flags |= SUBTITLE_PERSISTENT;
            subtitle->timer = 0;
        } else {
            subtitle->timer = frames;
        }
        subtitle->state = CAPTION_VISIBLE;
    }
}

#define SUBTITLE_LANGUAGE(name, id)                                            \
    void show_##name##_subtitle(float x, float y, char *text, int frames)      \
    {                                                                          \
        show_subtitle(x, y, text, frames, id);                                 \
    }

SUBTITLE_LANGUAGE(japanese, 0)
SUBTITLE_LANGUAGE(english, 1)
SUBTITLE_LANGUAGE(german, 2)
SUBTITLE_LANGUAGE(french, 3)
SUBTITLE_LANGUAGE(spanish, 4)
SUBTITLE_LANGUAGE(italian, 5)

void clear_subtitle(void)
{
#if (defined(JGR_EU) || defined(JGR_JP)) && !defined(NONMATCHING)
    if (current_subtitle) {
        delete_task(&current_subtitle->task);
    }
#elif defined(NONMATCHING)
    if (!current_subtitle) {
        return;
    }
    delete_task(&current_subtitle->task);
    current_subtitle = 0;
#else
    /* @bug the US release never empties current_subtitle. once its subtitle
     * has gone, a later clear_subtitle sets the delete flag in freed memory */
    delete_task(&current_subtitle->task);
#endif
}

Subtitle *create_subtitle(void)
{
    Task *parent = find_task(TASK_CAMERA_PARENT);
    int id = find_free_script_task_id();
    if (id < 0) {
        return 0;
    }
    return (Subtitle *)create_task(parent, update_subtitle, draw_subtitle,
                                   init_subtitle, destroy_subtitle,
                                   sizeof(Subtitle), id, TASK_WHEN_BUSY);
}

void init_subtitle(Task *task)
{
    Subtitle *subtitle = (Subtitle *)task;
    int i;
    subtitle->state = CAPTION_INIT;
    subtitle->flags = 0;
    for (i = 0; i < 255L; ++i) {
        subtitle->text[i] = 0;
    }
    subtitle->x = 0;
    subtitle->y = 0;
    subtitle->depth = 0;
    subtitle->timer = 0;
}

void update_subtitle(Task *task)
{
    switch (SUBTITLE(task)->state) {
    case CAPTION_INIT:
        SUBTITLE(task)->state = CAPTION_WAIT;
        break;
    case CAPTION_WAIT:
        break;
    case CAPTION_VISIBLE:
        if (!(SUBTITLE(task)->flags & SUBTITLE_PERSISTENT)) {
            SUBTITLE(task)->timer -= MOTION_STEP;
            if (SUBTITLE(task)->timer <= 0) {
                SUBTITLE(task)->state = CAPTION_DELETE;
            }
        }
        break;
    /* the caption states between CAPTION_VISIBLE and CAPTION_DELETE, which no
     * subtitle enters */
    case 3:
    case 4:
    case 5:
        break;
    case CAPTION_DELETE:
        delete_task(task);
        break;
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

void draw_subtitle(Task *task)
{
    Subtitle *subtitle = (Subtitle *)task;
    switch (subtitle->state) {
    case CAPTION_VISIBLE:
        draw_plain_text((int)subtitle->x, (int)subtitle->y, subtitle->depth,
                        subtitle->text);
        break;
    }
}

void destroy_subtitle(Task *task)
{
#if (defined(JGR_EU) || defined(JGR_JP)) && !defined(NONMATCHING)
    /* @bug this empties current_subtitle even when a newer subtitle has
     * replaced task, and clear_subtitle then misses the newer one */
    current_subtitle = 0;
#elif defined(NONMATCHING)
    if (current_subtitle == (Subtitle *)task) {
        current_subtitle = 0;
    }
#endif
}
