#include "object/stage_play.h"
#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "stages/group.h"
#include "object/area_events.h"
#include "stages/quads.h"
#include "task/stage.h"

/* update_stage_cells runs update_stage_quads on every fourth call, when
 * these bits of its call count are clear */
#define QUAD_UPDATE_MASK 3

static inline void change_area(int area)
{
    if (stage_area_callback) {
        stage_area_callback(area, stage_area);
    }
    stage_previous_area = stage_area;
    stage_area_ticks = 0;
    stage_area = area;
}

static inline void change_cell(int cell)
{
    if (stage_cell_callback) {
        stage_cell_callback(cell, stage_cell);
    }
    stage_previous_cell = stage_cell;
    stage_cell = cell;
}

#pragma opt_strength_reduction off
void update_stage_cells(void)
{
    int blocked, ended, lost;
#ifndef NONMATCHING
    unsigned tail, limit, pos;
    unsigned area_count;
    int cam_cell;
    unsigned i;
#endif
    int area, cell;
    static unsigned stage_update_tick;
    AreaEvent *event;

    if (camera_target_enabled) {
#ifdef NONMATCHING
        cell = camera_global_cell(camera_area, camera_cell);
        if (cell >= 0) {
            area = camera_area - 1;
            if (stage_area != area) {
                change_area(area);
            }
            if (stage_cell != cell) {
                change_cell(cell);
            }
        }
#else
        area = camera_area - 1;
        if ((unsigned)area < CAMERA_AREA_MAX && stage_area != area) {
            change_area(area);
        }
        cam_cell = camera_cell;
        if ((unsigned)cam_cell < (unsigned)stage_cell_count) {
            /* cell is camera_cell plus the cell counts of the areas before
             * stage_area. the original unrolls that sum. it adds the
             * counts in pairs, then the last one or two alone. pos and tail
             * are byte offsets into stage_area_cells */
            area_count = stage_area;
            cell = 0;
            i = 0;
            if (i < area_count) {
                limit = area_count - 2;
                if (area_count > 2) {
                    pos = 0;
                    do {
                        cell += *(unsigned *)(pos + (char *)stage_area_cells);
                        cell += ((unsigned *)((char *)stage_area_cells +
                                              (int)pos))[1];
                        i += 2;
                        pos += 2 * sizeof(unsigned);
                    } while (i < limit);
                }
                goto remainder;

                do {
                    cell += *(unsigned *)((char *)stage_area_cells + tail);
                    ++i;
                    tail += sizeof(unsigned);
                check_tail:;
                } while (i < area_count);
            }
            cell += cam_cell;
            if (stage_cell != cell) {
                change_cell(cell);
            }
        }
#endif
    } else {
        /* the original leaves cell or area unset if its lookup is null.
         * neither lookup is null, since reset_stage_cells installs both and
         * nothing else writes them */
#ifdef NONMATCHING
        cell = stage_cell;
        area = stage_area;
#endif
        if (stage_lookup_cell) {
            cell = stage_lookup_cell();
        }
#ifdef NONMATCHING
        if (stage_cell != cell && cell >= 0 && cell < stage_cell_count) {
            change_cell(cell);
        }
#else
        if (stage_cell != cell && cell >= 0) {
            change_cell(cell);
        }
#endif
#ifdef NONMATCHING
        if (stage_lookup_area && stage_cell >= 0 &&
            stage_cell < stage_cell_count) {
            area = stage_lookup_area();
        }
        if ((unsigned)area < CAMERA_AREA_MAX && stage_area != area) {
            change_area(area);
        }
#else
        if (stage_lookup_area) {
            area = stage_lookup_area();
        }
        if (stage_area != area) {
            change_area(area);
        }
#endif
    }
    if (!(stage_update_tick & QUAD_UPDATE_MASK)) {
        update_stage_quads();
    }
    event = find_area_event();
    if (event && area_event_callback) {
        area_event_callback(event, area_events_area);
        dispatch_area_events(event);
    }

    if (stage_timer_active) {
        ++stage_area_ticks;
        ++stage_elapsed;
#ifdef NONMATCHING
        if ((unsigned)stage_area < CAMERA_AREA_MAX) {
            ++stage_area_elapsed[stage_area];
        }
        --stage_timer;
        if ((unsigned)stage_area < CAMERA_AREA_MAX) {
            --stage_area_timers[stage_area];
        }
#else
        ++stage_area_elapsed[stage_area];
        --stage_timer;
        --stage_area_timers[stage_area];
#endif
        if (!stage_timer) {
            if (stage_timeout) {
                stage_timeout();
            }
            /* the end of stage_timer requests a timed clear under
             * PLAY_JET_TECHNIQUE, and time up under any other play state.
             * neither is requested while a failure, a stage clear or a
             * target clear is. nor is a timed clear requested after time
             * up, or time up after a timed clear */
            if (get_play_state() == PLAY_JET_TECHNIQUE) {
                blocked = 1;
                ended = 1;
                lost = 1;
                if (!stage_failure_requested() && !time_up_requested()) {
                    lost = 0;
                }
                if (!lost && !stage_clear_requested()) {
                    ended = 0;
                }
                if (!ended && !target_clear_requested()) {
                    blocked = 0;
                }
                if (!blocked) {
                    set_timed_clear_request(1);
                }
            } else {
                int other_busy =
                    stage_failure_requested() || timed_clear_requested() ||
                    stage_clear_requested() || target_clear_requested();
                if (!other_busy) {
                    set_time_up_request(1);
                }
            }
        }
#ifdef NONMATCHING
        if ((unsigned)stage_area < CAMERA_AREA_MAX &&
            !stage_area_timers[stage_area] && stage_area_timeout) {
            stage_area_timeout(stage_area);
        }
#else
        if (!stage_area_timers[stage_area] && stage_area_timeout) {
            stage_area_timeout(stage_area);
        }
#endif
    }
    ++stage_update_tick;
#ifndef NONMATCHING
    return;

remainder:
    tail = i * sizeof(unsigned);
    goto check_tail;
#endif
}
