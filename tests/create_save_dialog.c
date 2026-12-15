#include <assert.h>
#include "save/scene.h"

Task *create_save_dialog(Task *, int);

/* option_menu.c, which supplies save_handlers, also names pointer slots in
 * this buffer. the last is the 4 bytes at 0x230 */
unsigned char option_buffer[0x234];
static Task caller;
static SaveTask dialog;
static Task *created;
static int load, phase;

void update_save(SaveTask *s)
{
    (void)s;
}
void draw_save(SaveTask *s)
{
    (void)s;
}
void init_save(SaveTask *s)
{
    (void)s;
}
void destroy_save(SaveTask *s)
{
    (void)s;
}
void update_load(SaveTask *s)
{
    (void)s;
}
void draw_load(SaveTask *s)
{
    (void)s;
}
void init_load(SaveTask *s)
{
    (void)s;
}
void destroy_load(SaveTask *s)
{
    (void)s;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(phase == 0 && parent == &caller);
    assert(size == sizeof(SaveTask) && id == TASK_SAVE_DIALOG && flags == 0);
    assert(update == (TaskCallback)(load ? update_load : update_save));
    assert(draw == (TaskCallback)(load ? draw_load : draw_save));
    assert(init == (TaskCallback)(load ? init_load : init_save));
    assert(destroy == (TaskCallback)(load ? destroy_load : destroy_save));
    phase = 1;
    return created;
}

void select_card_music(void)
{
    assert(phase == 1);
    phase = 2;
}

int stop_vibration(void)
{
    assert(phase == 2);
    phase = 3;
    return -1;
}

static void check(int mode, Task *expected)
{
    phase = 0;
    load = mode != MODE_SAVE;
    created = expected;
    assert(create_save_dialog(&caller, mode) == expected);
    assert(phase == 3);
}

int main(void)
{
    check(MODE_SAVE, &dialog.task);
    check(MODE_LOAD, &dialog.task);
    check(-1, &dialog.task);
    check(2, 0);
    return 0;
}
