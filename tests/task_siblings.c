#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <zam.h>

/* Use Ninja's matrix stack with the host SH4ZAM backend. */
#define DREAMCAST
#include "task/draw.h"

static int pushes;
#undef njPushMatrixEx
#define njPushMatrixEx() (++pushes, zam_njPushMatrixEx())
#include "task/list.c"
#include "task/update.c"

RootTask root_task;
Task *camera_task, *alternate_camera;
int profile_enabled, queue_paused, queue_disabled, queue_busy;
static _Alignas(32) NinjaMatrix stack[8];
NinjaMatrix *_nj_current_matrix_ptr_;
Int _nj_stack_size_, _nj_max_stack_size_;

enum Scenario { NORMAL, PAUSE, DROP, REPARENT, RESET, FULL, DELETE_TREE };
static enum Scenario scenario;

void profile_time(TaskCallback call, Task *task, int draw)
{
    assert(!draw);
    call(task);
}

/* Compare the complete matrix and stack depth at each callback, including
 * destruction and the return to the caller. */
static void record(int id)
{
    NinjaMatrix matrix;
    assert(_nj_current_matrix_ptr_ == stack + _nj_stack_size_ - 1);
    assert(_nj_stack_size_ >= 1 && _nj_stack_size_ <= _nj_max_stack_size_);
    njGetMatrix(&matrix);
    printf("%d %d\n", id, _nj_stack_size_);
    fwrite(matrix, sizeof matrix, 1, stdout);
}

void free_task(Task *task)
{
    assert(!find_task(task->id));
    record(-task->id);
}

static void update(Task *task)
{
    record(task->id);
    njTranslate(0, task->id, 1, -2);
    njScale(0, 2, 1, 3);
    if (task->id == 4 && scenario == DROP) {
        task->flags |= TASK_DELETE_CHILDREN;
    }
    if (task->id == 7 && scenario == REPARENT) {
        delete_task_reparent_child(task);
    }
    if (task->id == 5 && scenario == RESET) {
        /* njSetCamera resets both the matrix and the stack. */
        _nj_current_matrix_ptr_ = stack;
        _nj_stack_size_ = 1;
        njUnitMatrix(0);
    }
}

int main(void)
{
    /* 4 has children 5 and 6. Its sibling 7 has a single child 8. */
    for (scenario = NORMAL; scenario <= DELETE_TREE; ++scenario) {
        Task a = {.id = 4, .update = update};
        Task b = {.id = 5, .update = update, .flags = TASK_WHEN_PAUSED};
        Task c = {.id = 6, .update = update};
        Task d = {.id = 7, .update = update};
        Task e = {.id = 8, .update = update};
        memset(tasks, 0, sizeof tasks);
        root_task.task.child = 0;
        reparent_task(&a, 0);
        reparent_task(&b, &a);
        reparent_task(&c, &a);
        reparent_task(&d, 0);
        reparent_task(&e, &d);
        queue_paused = scenario == PAUSE;
        profile_enabled = scenario == REPARENT;
        _nj_current_matrix_ptr_ = stack;
        _nj_stack_size_ = 1;
        _nj_max_stack_size_ = scenario == FULL ? 2 : 8;
        njUnitMatrix(0);
        njTranslate(0, 13, -5, 3);
        pushes = 0;
        update_tasks(0, 0);
        update_tasks(&a, scenario == DELETE_TREE);
        record(0);
        assert(_nj_stack_size_ == 1);
        if (scenario == NORMAL) {
            assert(pushes == (SHINE_SCENERY ? 3 : 5));
        } else if (scenario == DELETE_TREE) {
            assert(!pushes && !root_task.task.child);
        } else if (scenario == REPARENT) {
            assert(a.next == &e && e.parent == &root_task.task);
        }
    }
    return 0;
}
