#include "stages/stage_time.h"
#include "camera/camera.h"

int get_stage_area(void)
{
    return stage_area;
}

int get_stage_cell(void)
{
    return stage_cell;
}

void set_stage_cell(int cell)
{
    stage_cell = cell;
}

void set_stage_area_elapsed(int value, int area)
{
#ifdef NONMATCHING
    if ((unsigned)area >= CAMERA_AREA_MAX) {
        return;
    }
#endif
    stage_area_elapsed[area] = value;
}

void set_stage_timeout(void (*callback)(void))
{
    stage_timeout = callback;
}

void set_stage_timer(int value)
{
    stage_timer = value;
}

int get_stage_timer(void)
{
    return stage_timer;
}

void pause_stage_timer(void)
{
    stage_timer_active = 0;
}

void resume_stage_timer(void)
{
    stage_timer_active = 1;
}
