#include "stages/maps.h"

void set_stage_camera_map(CameraMap *map)
{
    stage_camera_map = map;
}

void clear_stage_camera_map(void)
{
    stage_camera_map = 0;
}
