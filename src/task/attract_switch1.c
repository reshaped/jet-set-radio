#include "task/attract_switch.h"
#include "task/attract_readiness.h"

void init_stage2_area_switch(Task *task)
{
}

void end_stage2_area_switch(Task *task)
{
}

static inline void load_area_2(Task *task)
{
    release_area_textures(0);
    release_area_textures(1);
    release_area_textures(3);
    load_area_textures(task, 2);
}

static inline void load_area_0(Task *task)
{
    release_area_textures(2);
    load_area_textures(task, 0);
}

void switch_stage2_cell_textures(Task *task, int cell, int old)
{
    if (old == 105 && cell == 104) {
        load_area_2(task);
    } else if (old == 92 && cell == 104) {
        load_area_2(task);
    } else if (old == 113 && cell == 112) {
        load_area_2(task);
    } else if (old == 112 && cell == 113) {
        load_area_0(task);
    } else if (cell == 106) {
        load_area_0(task);
    } else if (old == 92 && cell == 105) {
        load_area_0(task);
    } else if (old == 104 && cell == 105) {
        load_area_0(task);
    }
}
