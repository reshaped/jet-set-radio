#ifndef JGR_TASK_DRAW_H
#define JGR_TASK_DRAW_H

#include "motion/vector.h"
#include "task/queue.h"
#include "draw/matrix.h"
#include "motion/vec3.h"

/* the flags of a task's work, for drawing by stage plane crossings. a stage
 * plane moves a skater who crosses it by the plane's offset. the work holds
 * two offsets from crossings, offset and secondary, which TaskWork below
 * defines. a task's reference is the task that reference_id names */
enum {
    /* at each update, add the reference's offset to the task's own. draw the
     * task moved by its offset */
    WORK_FOLLOW = 0x200,
    /* draw the task a second time, moved by draw_offset, or by its work's
     * secondary while draw_offset is zero. a second draw whose move is zero
     * is skipped */
    WORK_REPEAT = 0x400,
    /* as WORK_REPEAT, but with the reference's secondary */
    WORK_REPEAT_REFERENCE = 0x800,
    /* WORK_FOLLOW and WORK_REPEAT_REFERENCE together */
    WORK_FOLLOW_AND_REPEAT = 0x1000
};

struct TaskWork {
    unsigned flags;
    /* resolve_plane_contacts sets offset in the work of each skater that
     * moves this tick. offset becomes that of the plane the skater crosses, or
     * zero. secondary is the opposite of the last plane offset crossed, or
     * zero before any */
    Vec3 offset, secondary;
    int reference_id;
};

/* the tasks registered as TASK_CAMERA and TASK_BUSY_CAMERA that this tick's
 * update reached, or null. a frame draws through alternate_camera while
 * queue_busy is set */
extern Task *camera_task, *alternate_camera;
/* restore_camera has draw_tasks draw the camera again after the task that
 * set it. restore_command would have draw_commands run the frame's camera
 * command again, but nothing in the game sets it */
extern int restore_camera, restore_command;
/* the offset of the last plane TASK_PLAYER crossed, or zero if it has
 * crossed none since its setup */
extern Vec3 draw_offset;

/* clear_fpu_registers zeroes FR0 to FR15 in the original. the port's does
 * nothing, since GCC's code keeps values in FR12 to FR15 across a call */
#ifdef NONMATCHING
static inline void clear_fpu_registers(void)
{
}
#else
void clear_fpu_registers(void);
#endif

/* for a draw callback that changes the view. once it returns, draw_tasks
 * resets the matrix and draws the camera again, before the task's children */
void request_camera_restore(void);
/* allocate a task's work, with zero offsets. call it once for a task.
 * free_task frees the work with the task. for TASK_PLAYER this also zeroes
 * draw_offset.
 *
 * the reference of a WORK_REPEAT_REFERENCE or WORK_FOLLOW_AND_REPEAT task
 * must exist when the task draws. while draw_offset is zero, the original's
 * draw_tasks finds the reference and reads its work without a null check */
void setup_task_work(Task *task, unsigned flags, int reference_id);
/* set current_camera and white lights. a frame draws through this when its
 * camera is missing or has no draw callback */
void default_lights(void);
/* update task, its later siblings and everything under them. pass a
 * parent's first child. with deleting nonzero it unlinks, destroys and frees
 * them all, updating none */
void update_tasks(Task *task, int deleting);
/* draw the same tasks, each before its children */
void draw_tasks(Task *task);
#if defined(DREAMCAST) && SHINE_SCENERY
void stage_predraw_save(void);
void stage_predraw_restore(void);
void stage_predraw_apply(void);
void predraw_stage_task(Task *root);
void finish_predraw_stage_task(void);
#endif

#endif
