#include "event/script_player.h"
#include "camera/camera.h"
#include "camera/camera_parent.h"

void apply_camera_to_player_view(void)
{
    CameraTask *task = (CameraTask *)find_task(CAMERA_TASK);
    if (task) {
        set_script_player_view(&task->camera);
    }
}

void request_camera_to_player_view(void)
{
    set_camera_cleanup_flags(CAM_CLEANUP_PLAYER_VIEW);
}
