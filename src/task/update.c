#include "task/draw.h"
#include "task/dispatch.h"

#if defined(DREAMCAST) && defined(NONMATCHING) && SHINE_SCENERY
#define SHARE_PARENT_MATRIX

/* A pop and push between siblings would rewrite the same matrix. Reload the
 * parent unless a callback reset the camera. */
static inline void restore_parent_matrix(Task *next)
{
    if (next && _nj_stack_size_ > 1) {
        shz_xmtrx_load_4x4((const shz_mat4x4_t *)(_nj_current_matrix_ptr_ - 1));
        return;
    }
    njPopMatrixEx();
    if (next) {
        njPushMatrixEx();
    }
}
#else
#define restore_parent_matrix(next) njPopMatrixEx()
#endif

void update_tasks(Task *task, int deleting)
{
    TaskCallback update;
    Task *next;

#ifdef SHARE_PARENT_MATRIX
    if (task && !deleting) {
        njPushMatrixEx();
    }
#endif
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
#ifndef SHARE_PARENT_MATRIX
            njPushMatrixEx();
#endif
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
#ifdef SHARE_PARENT_MATRIX
                if (task->child) {
                    update_tasks(task->child,
                                 task->flags & TASK_DELETE_CHILDREN);
                }
#else
                if (task->flags & TASK_DELETE_CHILDREN) {
                    update_tasks(task->child, 1);
                } else {
                    update_tasks(task->child, 0);
                }
#endif

                if (task->id == TASK_CAMERA) {
                    camera_task = task;
                }
                if (task->id == TASK_BUSY_CAMERA) {
                    alternate_camera = task;
                }
            }
            restore_parent_matrix(next);
        }
        task = next;
    }
}
