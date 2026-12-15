#include "task/draw.h"
#include "task/pool.h"

Vec3 draw_offset;

void request_camera_restore(void)
{
    restore_camera = 1;
}

void setup_task_work(Task *task, unsigned flags, int reference_id)
{
    task->work = syMalloc(sizeof(TaskWork));
#ifdef NONMATCHING
    if (!task->work) {
        return;
    }
#endif
    task->work->flags = flags;
    task->work->offset.x = 0;
    task->work->offset.y = 0;
    task->work->offset.z = 0;
    task->work->secondary.x = 0;
    task->work->secondary.y = 0;
    task->work->secondary.z = 0;
    task->work->reference_id = reference_id;
    if (task->id == TASK_PLAYER) {
        draw_offset.x = 0;
        draw_offset.y = 0;
        draw_offset.z = 0;
    }
}

void destroy_task_tree(Task *task)
{
    while (task) {
        Task *next = task->next;
        destroy_task_tree(task->child);
        destroy_task(task);
        free_task(task);
        task = next;
    }
}

void free_task(Task *task)
{
    if (task->work) {
        syFree(task->work);
    }
    syFree(task);
}
