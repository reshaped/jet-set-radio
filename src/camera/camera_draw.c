#include "stages/view.h"
#include "camera/view.h"
#include "stages/stage_cells.h"
#include "draw/ninja_state.h"
#include "camera/camera.h"
#include "player/player_view.h"
#include "task/queue.h"

void draw_camera(CameraTask *task)
{
    njSetCamera(&task->camera);
    update_light_direction();
    select_camera_cell_light();
    apply_camera_lighting();
    current_camera = task->camera;
    update_stage_view(&current_camera);
    if (camera_target_enabled) {
        if (request_end_busy) {
            PlayerView *view = (PlayerView *)find_task(TASK_CAMERA);
            if (view) {
                set_camera_target(&view->position);
            }
        } else {
            Vec3 point;
            point.x = task->camera.position.x + task->camera.direction.x;
            point.y = task->camera.position.y + task->camera.direction.y;
            point.z = task->camera.position.z + task->camera.direction.z;
            set_camera_target(&point);
        }
    }
}
