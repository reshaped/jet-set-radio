#include "camera/camera.h"

void set_camera_position(Vec3 *point)
{
    camera_position.valid = 1;
    camera_position.point = *point;
}
