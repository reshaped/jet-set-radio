#include "camera/camera.h"

void set_camera_target(Vec3 *point)
{
    camera_target.valid = 1;
    camera_target.point = *point;
}
