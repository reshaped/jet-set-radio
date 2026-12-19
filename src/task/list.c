#include "task/task.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "midpoint.h"

unsigned port_task_count;
unsigned short port_task_slots[TASK_COUNT];
unsigned short port_task_generation[TASK_COUNT];
static unsigned short slot_index[TASK_COUNT];
#endif

Task *tasks[TASK_COUNT];
TaskUsed task_used[TASK_COUNT];

void register_task(Task *task)
{
    if (task) {
#ifdef NONMATCHING
        if (task->id < 0 || task->id >= TASK_COUNT) {
            for (;;) {
            }
        }
#endif
        if (tasks[task->id]) {
            for (;;) {
            }
        }
        tasks[task->id] = task;
#if defined(DREAMCAST) && SHINE_SCENERY
        ++port_task_generation[task->id];
        slot_index[task->id] = port_task_count;
        port_task_slots[port_task_count++] = task->id;
#endif
    }
}

void append_task(Task *last, Task *parent, Task *task)
{
    while (last->next) {
        last = last->next;
    }
    last->next = task;
    task->prev = last;
    task->next = 0;
    task->parent = parent;
}

#ifdef NONMATCHING
/* A placement at rest is a world matrix. A new ancestor ends it for the
 * moved task and everything under it. */
static void end_rest(Task *task)
{
    for (; task; task = task->next) {
        task->flags &= ~TASK_AT_REST;
        end_rest(task->child);
    }
}
#endif

void reparent_task(Task *task, Task *parent)
{
    if (task) {
#ifdef NONMATCHING
        Task *ancestor;
        for (ancestor = parent; ancestor; ancestor = ancestor->parent) {
            if (ancestor == task) {
                return;
            }
        }
#endif
        unlink_task(task);
#ifdef NONMATCHING
        task->flags &= ~TASK_AT_REST;
        end_rest(task->child);
#endif
        register_task(task);
        if (parent) {
            if (parent->child) {
                append_task(parent->child, parent, task);
            } else {
                parent->child = task;
                task->parent = parent;
                task->prev = 0;
                task->next = 0;
            }
        } else if (root_task.task.child) {
            append_task(root_task.task.child, &root_task.task, task);
        } else {
            root_task.task.child = task;
            task->parent = &root_task.task;
            task->prev = 0;
            task->next = 0;
        }
    }
}

void delete_task(Task *task)
{
    if (task) {
        task->flags |= TASK_DELETE;
    }
}

void delete_task_reparent_child(Task *task)
{
    if (task) {
        task->flags |= TASK_DELETE | TASK_REPARENT_CHILD;
    }
}

void unlink_task(Task *task)
{
    Task *prev = task->prev;
    Task *next = task->next;
    Task *parent = task->parent;

    if (prev) {
        prev->next = next;
    } else if (parent) {
        parent->child = next;
    }
    if (next) {
        next->prev = prev;
    }
    task->prev = 0;
    task->next = 0;
    task->parent = 0;
#ifdef NONMATCHING
    if (task->id >= 0 && task->id < TASK_COUNT) {
        if (tasks[task->id] == task) {
#if defined(DREAMCAST) && SHINE_SCENERY
            unsigned last = port_task_slots[--port_task_count];
            unsigned index = slot_index[task->id];
            port_task_slots[index] = last;
            slot_index[last] = index;
#endif
            tasks[task->id] = 0;
        }
        task_used[task->id] = 1;
    }
#else
    tasks[task->id] = 0;
    task_used[task->id] = 1;
#endif
}

void destroy_task(Task *task)
{
    if (task->destroy) {
        task->destroy(task);
    }
}

Task *find_task(int id)
{
    if (id >= 0 && id < TASK_COUNT) {
        return tasks[id];
    }
    return 0;
}

int find_free_task_id(int first, int last)
{
    int i;

#ifdef NONMATCHING
    if (first < 0) {
        first = 0;
    }
    if (last >= TASK_COUNT) {
        last = TASK_COUNT - 1;
    }
    if (first > last) {
        return -1;
    }
#endif
    /* free IDs that no task gave up this tick come first */
    for (i = first; i <= last; ++i) {
        if (!tasks[i] && !task_used[i]) {
            return i;
        }
    }
    for (i = first; i <= last; ++i) {
        if (!tasks[i]) {
            return i;
        }
    }
    return -1;
}
