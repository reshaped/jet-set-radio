#include "task/trail.h"
#include "system/timer.h"
#include "collision/scan.h"
#include "stages/stage_cells.h"
#include "stages/stage_targets.h"
#include "effect/effect_camera.h"
#include "task/sliding_panel.h"
#include "task/draw.h"
#include "collision/regions.h"
#include "collision/follow.h"
#include "collision/respawn.h"

void update_game(void)
{
    int i;
    int changed = 0;
    unsigned start;

    syTmrGetCount();
    clear_fpu_registers();
#ifdef NONMATCHING
    clear_bytes(task_used, sizeof(task_used));
#else
    for (i = 0; i < TASK_COUNT; ++i) {
        task_used[i] = 0;
    }
#endif

    if (request_disable) {
        queue_disabled = 1;
    }
    if (request_enable) {
        queue_disabled = 0;
    }
    if (queue_disabled) {
        queue_paused = 0;
    } else {
        if (request_pause) {
            queue_paused = 1;
            changed = 1;
        }
        if (request_resume) {
            queue_paused = 0;
            changed = 1;
        }
    }
    if (request_busy) {
        queue_busy = 1;
        changed = 1;
    }
    if (request_end_busy) {
        queue_busy = 0;
        changed = 1;
    }
    request_disable = 0;
    request_enable = 0;
    request_busy = 0;
    request_end_busy = 0;
    request_pause = 0;
    request_resume = 0;

    if (!queue_paused && !queue_disabled && !queue_busy) {
        /* camera_commands[QUEUE_COUNT - 1], as a byte offset */
        unsigned last_offset = (QUEUE_COUNT - 1) * sizeof(*camera_commands);
        free_commands(*(Command **)((char *)&camera_commands + last_offset));
        free_commands(scene_commands[QUEUE_COUNT - 1]);
        /* long is as wide as int on the SH-4, so 0L is 0 */
        for (i = QUEUE_COUNT - 1; i > 0L; --i) {
            camera_commands[i] = camera_commands[i - 1];
            scene_commands[i] = scene_commands[i - 1];
        }
        camera_commands[0] = 0;
        scene_commands[0] = 0;
        queue_tail = &scene_commands[0];
    } else {
        queue_tail = 0;
    }

    if (!queue_paused && !queue_disabled && !queue_busy) {
        clear_collisions();
        reset_plane_contacts();
        reset_target_queries();
        reset_regions();
        reset_follow_volumes();
        reset_respawn_volumes();
    }
    if (!queue_paused && !queue_disabled) {
        reset_camera_position();
    }
    update_sliding_panel();
    begin_trail_frame();
    if (changed) {
        request_trail_clear();
    }

    njUnitMatrix(0);
    camera_task = 0;
    alternate_camera = 0;
    if (root_task.task.child) {
        update_tasks(root_task.task.child, 0);
    }

    if (!queue_paused && !queue_disabled && !queue_busy) {
        /* the checks are timed, and the time is dropped */
        start = syTmrGetCount();
        check_collisions();
        resolve_plane_contacts();
        check_target_queries();
        check_regions();
        check_follow_volumes();
        check_respawn_volumes();
        syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));
    }
    if (!queue_paused && !queue_disabled) {
        update_effect_setting();
    }
}
