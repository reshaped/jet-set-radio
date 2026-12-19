#include "task/task.h"
#include "draw/matrix.h"
#include "task/pool.h"

#ifdef NONMATCHING
#ifdef DREAMCAST
#include "crash.h"
#include "shine_stage.h"

extern void syMallocStat(unsigned *total, unsigned *largest);
#endif

static Task *allocate_task(unsigned size, int id)
{
    Task *task = 0;
    if (size >= sizeof(Task)) {
        task = syMalloc(size);
#if defined(DREAMCAST) && SHINE_SCENERY
        if (!task) {
            /* A live task takes priority over a reloadable world. Unload
             * keeps the DMA target if the drive cannot cancel its read. */
            shine_stage_unload();
            task = syMalloc(size);
        }
#endif
    }
    if (!task) {
#ifdef DREAMCAST
        unsigned total, largest;
        syMallocStat(&total, &largest);
        crash_task_heap(id, size, total, largest);
#else
        (void)id;
        for (;;) {
        }
#endif
    }
    return task;
}
#endif

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
#ifdef NONMATCHING
    Task *task = allocate_task(size, id);
#else
    Task *task = syMalloc(size);
#endif
    clear_bytes(task, size);
    task->flags = flags;
    task->update = update;
    task->draw = draw;
    task->init.simple = init;
    task->destroy = destroy;
    task->id = id;
    njUnitMatrix(MATRIX_ARG(task->matrix));
    task->flags |= TASK_NEW;
    register_task(task);

    if (parent) {
        if (parent->child) {
            append_task(parent->child, parent, task);
        } else {
            parent->child = task;
            task->parent = parent;
        }
    } else if (root_task.task.child) {
        append_task(root_task.task.child, &root_task.task, task);
    } else {
        root_task.task.child = task;
        task->parent = &root_task.task;
    }
    if (task->init.simple) {
        task->init.simple(task);
    }
    return task;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
#ifdef NONMATCHING
    Task *task = allocate_task(size, id);
#else
    Task *task = syMalloc(size);
#endif
    clear_bytes(task, size);
    task->flags = flags;
    task->update = update;
    task->draw = draw;
    task->init.with_arg = init;
    task->destroy = destroy;
    task->id = id;
    njUnitMatrix(MATRIX_ARG(task->matrix));
    task->flags |= TASK_NEW;
    register_task(task);

    if (parent) {
        if (parent->child) {
            append_task(parent->child, parent, task);
        } else {
            parent->child = task;
            task->parent = parent;
        }
    } else if (root_task.task.child) {
        append_task(root_task.task.child, &root_task.task, task);
    } else {
        root_task.task.child = task;
        task->parent = &root_task.task;
    }
    if (task->init.with_arg) {
        task->init.with_arg(task, arg);
    }
    return task;
}
