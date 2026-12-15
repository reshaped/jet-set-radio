#include "task/task.h"
#include "draw/matrix.h"
#include "task/pool.h"

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    Task *task;
#ifdef NONMATCHING
    if (size < sizeof(Task)) {
        for (;;) {
        }
    }
#endif
    task = syMalloc(size);
#ifdef NONMATCHING
    if (!task) {
        for (;;) {
        }
    }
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
    Task *task;
#ifdef NONMATCHING
    if (size < sizeof(Task)) {
        for (;;) {
        }
    }
#endif
    task = syMalloc(size);
#ifdef NONMATCHING
    if (!task) {
        for (;;) {
        }
    }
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
