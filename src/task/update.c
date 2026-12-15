#include "task/draw.h"
#include "task/dispatch.h"

void update_tasks(Task *task, int deleting)
{
    TaskCallback update;
    Task *next;

    while (task) {
        /* read before the update, which can move the task, and before the
         * task is freed */
        next = task->next;
        if (deleting) {
            update_tasks(task->child, 1);
            unlink_task(task);
            destroy_task(task);
            free_task(task);
        } else {
            njPushMatrixEx();
            update = task->update;
            task->flags &= ~(TASK_MATRIX | TASK_NEW | TASK_DELETE_CHILDREN);

            if (task->work &&
                (task->work->flags & (WORK_FOLLOW | WORK_FOLLOW_AND_REPEAT))) {
                Task *reference = find_task(task->work->reference_id);
                if (reference && reference->work) {
                    task->work->offset.x += reference->work->offset.x;
                    task->work->offset.y += reference->work->offset.y;
                    task->work->offset.z += reference->work->offset.z;
                }
            }
            if (update) {
                if (!(task->flags & TASK_DELETE)) {
                    if (queue_disabled) {
                        if (task->flags & TASK_WHEN_DISABLED) {
                            CALL_UPDATE(update, task);
                        }
                    } else if (queue_paused) {
                        if (task->flags & TASK_WHEN_PAUSED) {
                            CALL_UPDATE(update, task);
                        }
                    } else if (queue_busy) {
                        if (task->flags & TASK_WHEN_BUSY) {
                            CALL_UPDATE(update, task);
                        }
                    } else {
                        CALL_UPDATE(update, task);
                    }
                }
            } else {
                task->flags |= TASK_DELETE | TASK_REPARENT_CHILD;
            }
            if (task->flags & TASK_DELETE) {
                if (task->flags & TASK_REPARENT_CHILD) {
                    if (task->child && !task->next) {
                        next = task->child;
                    }
                    reparent_task(task->child, task->parent);
                    unlink_task(task);
                    destroy_task(task);
                    free_task(task);
                } else {
                    update_tasks(task->child, 1);
                    unlink_task(task);
                    destroy_task(task);
                    free_task(task);
                }
            } else {
                if (task->flags & TASK_DELETE_CHILDREN) {
                    update_tasks(task->child, 1);
                } else {
                    update_tasks(task->child, 0);
                }

                if (task->id == TASK_CAMERA) {
                    camera_task = task;
                }
                if (task->id == TASK_BUSY_CAMERA) {
                    alternate_camera = task;
                }
            }
            njPopMatrixEx();
        }
        task = next;
    }
}
