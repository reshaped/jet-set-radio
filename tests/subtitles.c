#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "draw/matrix.h"
#include "event/script.h"
#include "text/text.h"

/* a subtitle's text holds SUBTITLE_BYTES, its terminator included. drawn
 * holds as much */
#define SUBTITLE_BYTES 256

int language;
static Task *latest;
static char drawn[SUBTITLE_BYTES];

Task *find_task(int id)
{
    return 0;
}
int find_free_script_task_id(void)
{
    return 2392;
}
void njGetMatrix(NJS_MATRIX *matrix)
{
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    latest = calloc(1, size);
    latest->update = update;
    latest->draw = draw;
    latest->destroy = destroy;
    init(latest);
    return latest;
}

void delete_task(Task *task)
{
    assert(task && !(task->flags & TASK_DELETE));
    task->flags |= TASK_DELETE;
}

void draw_plain_text(int x, int y, float depth, const char *text)
{
    assert(strlen(text) < sizeof(drawn));
    strcpy(drawn, text);
}

static void destroy(Task *task)
{
    assert(task->flags & TASK_DELETE);
    task->destroy(task);
    free(task);
}

int main(void)
{
    char message[300];
    /* the port clears nothing when no subtitle is up */
    clear_subtitle();
    show_japanese_subtitle(0, 0, "first", -1);
    Task *first = latest;
    first->draw(first);
    assert(!strcmp(drawn, "first"));
    /* only the current language, 0, shows a line */
    show_english_subtitle(0, 0, "other language", -1);
    assert(latest == first && !(first->flags & TASK_DELETE));

    /* the port cuts a longer line to 255 bytes. the port also deletes the
     * persistent line a new one replaces */
    memset(message, 'a', sizeof(message));
    message[sizeof(message) - 1] = 0;
    show_japanese_subtitle(0, 0, message, -1);
    destroy(first);
    latest->draw(latest);
    assert(strlen(drawn) == sizeof(drawn) - 1);
    /* the port forgets the subtitle it clears, so a second clear deletes
     * nothing */
    clear_subtitle();
    clear_subtitle();
    destroy(latest);

    /* a 1-frame line expires on its first update and deletes itself on the
     * second. the port's destroy_subtitle forgets it, so the last clear
     * deletes nothing */
    show_japanese_subtitle(0, 0, "timed", 1);
    latest->update(latest);
    latest->update(latest);
    destroy(latest);
    clear_subtitle();
    return 0;
}
