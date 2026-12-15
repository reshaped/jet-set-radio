#include "motion/shadow.h"
#include "timing.h"
#include "stages/stage_cells.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "motion/camera.h"

/* stage_area_cells at a byte offset, by which the original's sum steps */
#define AREA_COUNTS_AT(bytes) ((unsigned *)((char *)stage_area_cells + (bytes)))

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_strength_reduction off
#endif
void update_camera(CameraTask *task)
{
    Vec3 point, direction, position, result;
#ifndef NONMATCHING
    unsigned tail, i, limit, pos, area_count;
    int area;
#endif
    int cell;

    apply_camera_request(task);
    switch (task->state) {
    case CAM_INIT:
        task->state = CAM_HOLD;
        break;
    case CAM_HOLD:
        /* no clip resamples the pose here. the rotation and offset below
         * therefore move it again on every update */
        break;
    case CAM_PLAY_ONCE: {
#if defined(JGR_EU) || defined(JGR_JP)
        float sample = can_interpolate_camera(task, task->frame)
                           ? task->frame
                           : floorf(task->frame);
#else
        float sample = task->frame;
#endif
        evaluate_camera(&task->camera, task->base_camera, task->motion, sample);
        task->frame += MOTION_STEP;
        if (task->frame >= task->motion->frames + (-1.0F)) {
            task->frame = 0;
            task->state = CAM_HOLD;
        }
        break;
    }
    case CAM_PLAY_PING_PONG: {
#if defined(JGR_EU) || defined(JGR_JP)
        float sample = !can_interpolate_camera(task, task->frame)
                           ? floorf(task->frame)
                           : task->frame;
#else
        float sample = task->frame;
#endif
        evaluate_camera(&task->camera, task->base_camera, task->motion, sample);
        if (!task->reverse) {
            float last;
            task->frame += MOTION_STEP;
            if (task->frame >= (last = task->motion->frames + (-1.0F))) {
                task->frame = last;
                task->reverse = 1;
            }
        } else {
            task->frame -= MOTION_STEP;
            if (task->frame <= 0) {
                task->frame = 0;
                task->reverse = 0;
            }
        }
        break;
    }
    }

    njPushMatrix(0);
    position.x = task->camera.position.x;
    position.y = task->camera.position.y;
    position.z = task->camera.position.z;
    direction.x = task->camera.direction.x;
    direction.y = task->camera.direction.y;
    direction.z = task->camera.direction.z;

    njUnitMatrix(0);
    njRotateEx(&task->rotation, 0);
    njCalcVector(0, &position, &result);
    task->camera.position.x = result.x + task->offset.x;
    task->camera.position.y = result.y + task->offset.y;
    task->camera.position.z = result.z + task->offset.z;
    njCalcVector(0, &direction, &result);
    task->camera.direction.x = result.x;
    task->camera.direction.y = result.y;
    task->camera.direction.z = result.z;
    njPopMatrix(1);

    /* the camera map numbers areas from one, and cells from zero within an
     * area. the stage numbers its cells in one run, area after area */
    if (camera_target_enabled) {
#ifdef NONMATCHING
        cell = camera_global_cell(camera_area, camera_cell);
        if (cell >= 0) {
            set_stage_cell(cell);
        }
#else
        /* the first cell of camera_area is the sum of the earlier areas'
         * counts. the original adds them two at a time, then the rest one at
         * a time. camera_area is 1 or more here. the stage sets it so with
         * camera_target_enabled, and update_camera_cell copies a map's area */
        area = camera_area;
        area_count = area - 1;
        cell = 0;
        i = 0;
        if (i < area_count) {
            limit = area - 3;
            if (area_count > 2) {
                pos = 0;
                do {
                    cell += AREA_COUNTS_AT(pos)[0];
                    cell += AREA_COUNTS_AT(pos)[1];
                    i += 2;
                    pos += 2 * sizeof(unsigned);
                } while (i < limit);
            }
            goto remainder;

            do {
                cell += AREA_COUNTS_AT(tail)[0];
                ++i;
                tail += sizeof(unsigned);
            check_tail:;
            } while (i < area_count);
        }
        set_stage_cell(cell + camera_cell);
#endif
    }

    point.x = task->camera.position.x;
    point.y = task->camera.position.y;
    point.z = task->camera.position.z;
    set_camera_position(&point);
    set_shadow_projection_scale(PLAY_SHADOW_XZ * EVENT_SHADOW_SCALE,
                                PLAY_SHADOW_Y * EVENT_SHADOW_SCALE,
                                PLAY_SHADOW_XZ * EVENT_SHADOW_SCALE);
    return;

#ifndef NONMATCHING
remainder:
    tail = i * sizeof(unsigned);
    goto check_tail;
#endif
}
