#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "collision/pool.h"
#include "stages/resources.h"
#include "stages/maps.h"
#include "task/event.h"
#ifdef NONMATCHING
#include <stdint.h>
#endif

/* the first byte of the Dreamcast's system RAM, in the SH-4's cached P1
 * area */
#define SYSTEM_RAM 0x8c000000U

int lookup_stage_area(void)
{
    /* @bug nothing sets stage_cell_areas, so the original reads through
     * null. update_stage_cells calls this throughout the final stage, which
     * never calls init_stage_visibility */
#ifdef NONMATCHING
    if (!stage_cell_areas || stage_cell < 0 || stage_cell >= stage_cell_count) {
        return stage_area;
    }
#endif
    return stage_cell_areas[stage_cell];
}

int find_stage_player_cell(void)
{
    int cell;
    Hit *hit;
    if (event_in_progress()) {
        return -1;
    }
#ifdef NONMATCHING
    if (!stage_cell_hits) {
        return -1;
    }
#endif
    for (cell = 0; cell < stage_cell_count; ++cell) {
        hit = stage_cell_hits[cell];
        /* every hit list ends in null. the Dreamcast builds stop at any link
         * not above SYSTEM_RAM, null among them. a host's pointers can lie
         * anywhere, so a host build stops at null alone */
#if defined(NONMATCHING) && !defined(__sh__)
        while (hit) {
#elif defined(NONMATCHING)
        while ((uintptr_t)hit > SYSTEM_RAM) {
#else
        while ((unsigned)hit > SYSTEM_RAM) {
#endif
            if (hit->id == TASK_PLAYER) {
                return cell;
            }
            hit = hit->next;
        }
    }
    return -1;
}

#pragma opt_common_subs off
void init_stage_visibility(void (*enter_area)(int, int),
                           void (*change_cell)(int, int),
                           CellVisibility *visibility, CameraMap *map,
                           int count, unsigned *counts, int cell)
{
    unsigned total, area;

#ifdef NONMATCHING
    if (!counts || count <= 0 || cell < 0 || cell >= count) {
        camera_target_enabled = 0;
        clear_stage_camera_map();
        return;
    }
    total = 0;
    for (area = 0; area < CAMERA_AREA_MAX; ++area) {
        if (counts[area] > (unsigned)count - total) {
            camera_target_enabled = 0;
            clear_stage_camera_map();
            return;
        }
        total += counts[area];
    }
    total = 0;
    for (area = 0; area < CAMERA_AREA_MAX; ++area) {
        if ((unsigned)cell - total < counts[area]) {
            break;
        }
        total += counts[area];
    }
    if (area >= CAMERA_AREA_MAX) {
        camera_target_enabled = 0;
        clear_stage_camera_map();
        return;
    }
    stage_area_callback = enter_area;
    stage_cell_callback = change_cell;
    stage_visibility = visibility;
    stage_cell_count = count;
    stage_area_cells[0] = counts[0];
    stage_area_cells[1] = counts[1];
    stage_area_cells[2] = counts[2];
    stage_area_cells[3] = counts[3];
    stage_area_cells[4] = counts[4];
    stage_area_cells[5] = counts[5];
    stage_cell = cell;
    stage_previous_cell = -1;
    set_stage_camera_map(map);
    camera_target_enabled = 1;
    camera_cell = (int)((unsigned)cell - total);
    camera_area = (int)(area + 1);
    stage_start_cell = camera_cell;
    stage_start_area = camera_area;
#else
    stage_area_callback = enter_area;
    stage_cell_callback = change_cell;
    stage_visibility = visibility;
    stage_cell_count = count;
    stage_area_cells[0] = counts[0];
    stage_area_cells[1] = counts[1];
    stage_area_cells[2] = counts[2];
    stage_area_cells[3] = counts[3];
    stage_area_cells[4] = counts[4];
    stage_area_cells[5] = counts[5];
    stage_cell = cell;
    stage_previous_cell = -1;
    set_stage_camera_map(map);
    camera_target_enabled = 1;

    total = 0;
    for (area = 0; area < CAMERA_AREA_MAX; ++area) {
        total += stage_area_cells[area];
        if (total > (unsigned)cell) {
            break;
        }
    }
    total -= stage_area_cells[area];
    camera_cell = cell - total;
    camera_area = area + 1;
    stage_start_cell = camera_cell;
    stage_start_area = camera_area;
#endif
}

void disable_stage_visibility(void)
{
    camera_target_enabled = 0;
    clear_stage_camera_map();
}

/* a cell sees itself, whether or not its neighbor list names it */
int cell_sees(int cell, int target)
{
    int *visible;
#ifdef NONMATCHING
    if (cell >= 0 && cell < stage_cell_count && target >= 0 &&
        target < stage_cell_count) {
        if (cell == target) {
            return 1;
        }
        if (!stage_visibility || !stage_visibility[cell].visible) {
            return 0;
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (*visible == target) {
                return 1;
            }
            ++visible;
        }
    }
#else
    if (cell >= 0) {
        if (cell == target) {
            return 1;
        }
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            if (*visible == target) {
                return 1;
            }
            ++visible;
        }
    }
#endif
    return 0;
}
