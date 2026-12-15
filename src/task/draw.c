#include "task/draw.h"
#include "motion/motion.h"
#include "task/dispatch.h"

int restore_camera;

/* @bug task->flags | TASK_MATRIX is never zero, so every pass applies the
 * task's matrix, whether or not its update set the flag */
static inline void draw_pass(Task *task, TaskCallback draw)
{
    if (task->flags | TASK_MATRIX) {
        njMultiMatrix(0, MATRIX_ARG(task->matrix));
    }
    CALL_DRAW(draw, task);
}

void draw_tasks(Task *task)
{
    TaskCallback draw;
    TaskWork *work;
    Vec3 *offset;
    int visible;

    while (task) {
        restore_camera = 0;
        visible = 0;
        if (task->id != TASK_CAMERA && task->id != TASK_BUSY_CAMERA) {
            draw = task->draw;
            if (!(task->flags & TASK_NEW) && draw) {
                if (queue_paused) {
                    if (task->flags & TASK_WHEN_PAUSED) {
                        visible = 1;
                    }
                } else if (queue_busy) {
                    if (task->flags & TASK_WHEN_BUSY) {
                        visible = 1;
                    }
                } else {
                    visible = 1;
                }
            }
        }
        if (visible) {
#ifdef NONMATCHING
            /* the original saves the matrix around all of a task's passes.
             * each pass saves it as well, so the port keeps the outer save
             * only for a translation */
            int translated =
                task->work &&
                (task->work->flags & (WORK_FOLLOW | WORK_FOLLOW_AND_REPEAT));
            if (translated) {
                njPushMatrixEx();
                njTranslateEx(&task->work->offset);
            }
#else
            njPushMatrixEx();
            if (task->work &&
                (task->work->flags & (WORK_FOLLOW | WORK_FOLLOW_AND_REPEAT))) {
                njTranslateEx(&task->work->offset);
            }
#endif
            njPushMatrixEx();
            draw_pass(task, draw);
            njPopMatrixEx();
            if (task->work) {
                if (task->work->flags & (WORK_REPEAT | WORK_REPEAT_REFERENCE)) {
                    njPushMatrixEx();
                    if (njScalor(&draw_offset) != 0) {
                        njTranslateEx(&draw_offset);
                        draw_pass(task, draw);
                    } else {
                        work = task->work;
                        if (work->flags & WORK_REPEAT_REFERENCE) {
#ifdef NONMATCHING
                            Task *ref = find_task(work->reference_id);
                            work = ref ? ref->work : 0;
#else
                            work = find_task(work->reference_id)->work;
#endif
                            if (work) {
                                offset = &work->secondary;
                            } else {
                                offset = 0;
                            }
                        } else {
                            offset = &work->secondary;
                        }
                        if (offset && njScalor(offset) != 0) {
                            njTranslateEx(offset);
                            draw_pass(task, draw);
                        }
                    }
                    njPopMatrixEx();
                }
                if (task->work->flags & WORK_FOLLOW_AND_REPEAT) {
                    njPushMatrixEx();
                    if (njScalor(&draw_offset) != 0) {
                        njTranslateEx(&draw_offset);
                        draw_pass(task, draw);
                    } else {
#ifdef NONMATCHING
                        Task *ref = find_task(task->work->reference_id);
                        work = ref ? ref->work : 0;
#else
                        work = find_task(task->work->reference_id)->work;
#endif
                        if (work) {
                            offset = &work->secondary;
                            if (njScalor(offset) != 0) {
                                njTranslateEx(offset);
                                draw_pass(task, draw);
                            }
                        }
                    }
                    njPopMatrixEx();
                }
            }
#ifdef NONMATCHING
            if (translated) {
                njPopMatrixEx();
            }
#else
            njPopMatrixEx();
#endif
        }
        if (restore_camera) {
            njUnitMatrix(0);
            if (queue_busy) {
                if (alternate_camera) {
                    draw = alternate_camera->draw;
                    if (draw) {
                        CALL_DRAW(draw, alternate_camera);
                    } else {
                        default_lights();
                    }
                } else {
                    default_lights();
                }
            } else {
                if (camera_task) {
                    draw = camera_task->draw;
                    if (draw) {
                        CALL_DRAW(draw, camera_task);
                    } else {
                        default_lights();
                    }
                } else {
                    default_lights();
                }
            }
        }
        draw_tasks(task->child);
        task = task->next;
    }
}
