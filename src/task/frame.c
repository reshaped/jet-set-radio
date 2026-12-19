#include "task/draw.h"
#include "system/timer.h"
#include "camera/camera.h"
#include "task/sliding_panel.h"
#include "task/trail.h"
#include "motion/mesh.h"
#include "task/dispatch.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "player/player.h"
#endif

void njFadeDisable(void);

void draw_frame(void)
{
    syTmrGetCount();
    njFadeDisable();
    njUnitMatrix(0);
    reset_camera_target();
    draw_sliding_panel();
    /* the camera draws first, since its callback sets the view for the rest
     * of the frame. default_lights stands in for a missing camera or
     * callback */
    if (queue_busy) {
        if (alternate_camera) {
            if (alternate_camera->draw) {
                CALL_DRAW(alternate_camera->draw, alternate_camera);
            } else {
                default_lights();
            }
        } else {
            default_lights();
        }
    } else {
        if (camera_task) {
            if (camera_task->draw) {
                CALL_DRAW(camera_task->draw, camera_task);
            } else {
                default_lights();
            }
        } else {
            default_lights();
        }
    }
    clear_fpu_registers();
    update_camera_cell();
    setup_view_cone(&current_camera);
    if (root_task.task.child) {
#if defined(DREAMCAST) && SHINE_SCENERY
        predraw_stage_task(root_task.task.child);
#endif
        draw_tasks(root_task.task.child);
#if defined(DREAMCAST) && SHINE_SCENERY
        finish_predraw_stage_task();
#endif
    }
    if (queue_paused && queue_frame < QUEUE_COUNT) {
        if (camera_commands[queue_frame]) {
            camera_commands[queue_frame]->execute(camera_commands[queue_frame]);
        }
        reset_camera_target();
        update_camera_cell();
        draw_commands(scene_commands[queue_frame]);
    }
    clear_fpu_registers();
    draw_trails();
#if defined(DREAMCAST) && SHINE_SCENERY
    draw_deferred_player_shadow();
#endif
    clear_fpu_registers();
}
