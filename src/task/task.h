#ifndef JGR_TASK_H
#define JGR_TASK_H

#include "task/ids.h"

/* a node of the task tree under root_task. update_tasks and draw_tasks
 * visit a task, then its children, then its next sibling */
typedef struct Task Task;
typedef struct TaskWork TaskWork;
typedef void (*TaskCallback)(Task *);
typedef void (*TaskInit)(Task *, void *);

enum TaskFlags {
    TASK_DELETE = 1,
    TASK_REPARENT_CHILD = 2,
    TASK_MATRIX = 4,
    TASK_WHEN_DISABLED = 8,
    TASK_WHEN_PAUSED = 16,
    TASK_WHEN_BUSY = 32,
    TASK_NEW = 0x40,
    TASK_DELETE_CHILDREN = 0x80,
#ifdef NONMATCHING
    /* The callback applies its own matrix after culling. A task with
     * follow or repeat work always uses draw_tasks' normal passes. */
    TASK_DEFER_MATRIX = 0x100,
    /* The next tick will leave this task's world matrix unchanged. */
    TASK_AT_REST = 0x200
#endif
};

struct Task {
    unsigned flags;
    int id;
    TaskCallback update;
    union {
        TaskCallback simple;
        TaskInit with_arg;
    } init;
    TaskCallback destroy;
    TaskCallback draw;
    Task *parent;
    Task *child;
    Task *prev;
    Task *next;
    TaskWork *work;
    float matrix[4][4];
};

typedef struct {
    Task task;
    int counter;
} RootTask;

extern RootTask root_task;
/* the registry: tasks[id] is the task registered under id, or null */
extern Task *tasks[TASK_COUNT];
/* task_used[id] is 1 once unlink_task has given up id this tick. it stays
 * 1 if a task takes id again. update_game clears it as each tick starts */
#ifdef DREAMCAST
typedef unsigned char TaskUsed;
#else
typedef int TaskUsed;
#endif
extern TaskUsed task_used[TASK_COUNT];

/* start the tree, the registry and the command histories empty, without
 * freeing what they held */
void init_task_system(void);
/* game_frame runs update_game each tick, then draw_frame while
 * display_enabled is set */
void update_game(void);
void draw_frame(void);
/* destroy and free every task, then free the command histories. the
 * registry keeps each freed task, and find_task returns it, until
 * init_task_system runs */
void shutdown_task_system(void);

/* create a task of size bytes, at least sizeof(Task), with Task the first
 * member of its type. the task starts zeroed but for the arguments and a
 * unit matrix. TASK_NEW keeps draw_tasks off it until update_tasks first
 * reaches it. register_task enters it under id. it then becomes parent's
 * last child, or the root's when parent is null. its init runs last, so it
 * can find itself and its parent. create_task_with_arg passes arg on to
 * init.
 *
 * the port never returns when syMalloc fails, or for a size below
 * sizeof(Task) */
/* @bug when syMalloc fails, the original writes through a null pointer */
Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags);
Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags);
/* enter task in the registry under its ID. it never returns if a task is
 * already registered under the ID. the port never returns for an ID outside
 * the registry either */
/* @bug the original doesn't test the ID. find_free_task_id and
 * reserve_task_id return -1 with no ID free, and some callers create a task
 * under it. the original then writes the task to the word before tasks, or
 * never returns when that word is set */
void register_task(Task *task);
void append_task(Task *last, Task *parent, Task *task);
/* move task, keeping its ID, to the end of parent's children, or the
 * root's when parent is null */
void reparent_task(Task *task, Task *parent);
/* mark task for deletion. update_tasks deletes it when it next reaches it,
 * later this tick or in the next. a task that deletes itself in its update
 * goes as soon as the update returns. the task's children go before it.
 * each task is unlinked, which frees its ID, then destroyed, then freed */
void delete_task(Task *task);
/* delete task as delete_task does, but move its first child to the end of
 * its parent's children first. any other child stays registered, under the
 * freed task, so give it at most one child. update_tasks deletes a task
 * without an update callback this way */
void delete_task_reparent_child(Task *task);
void unlink_task(Task *task);
void destroy_task(Task *task);
/* destroy and free task, its later siblings and everything under them,
 * children before parents. none is unlinked, and their IDs stay taken */
void destroy_task_tree(Task *task);
void free_task(Task *task);
Task *find_task(int id);
/* a free ID from first to last, both included, or -1 if none is. an ID
 * that no task gave up this tick comes first. the ID stays free until a
 * task registers under it */
int find_free_task_id(int first, int last);
/* reserve the first unreserved ID from first to last, both included. it
 * returns the ID, or -1 if none is free. first and last must lie from
 * TASK_STAGE_SPAWN_FIRST to TASK_AREA_GRAFFITI_LAST. the ID stays reserved
 * until release_task_id, whatever the registry holds */
int reserve_task_id(unsigned first, unsigned last);
void release_task_id(unsigned id);

Task *create_camera_task(Task *parent, TaskCallback update, TaskCallback draw,
                         TaskCallback init, TaskCallback destroy,
                         unsigned size);
Task *create_camera_task_with_arg(Task *parent, TaskCallback update,
                                  TaskCallback draw, TaskInit init,
                                  TaskCallback destroy, unsigned size,
                                  void *arg);
Task *create_busy_camera_task(Task *parent, TaskCallback update,
                              TaskCallback draw, TaskCallback init,
                              TaskCallback destroy, unsigned size);

#endif
