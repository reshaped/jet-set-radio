#include "draw/ninja_state.h"
#include "object/route_marker.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* where draw_route_marker centers the arrow and the symbol on the screen */
#define MARKER_X 320
#define ARROW_Y 70
#define ARROW_Z -2
#define SYMBOL_Y 150
#define SYMBOL_Z -1.2F

void init_route_marker(Task *task);
void update_route_marker(Task *task);
void draw_route_marker(Task *task);
void destroy_route_marker(Task *task);

Task *create_route_marker(Task *parent)
{
    Task *task = find_task(TASK_ROUTE_MARKER);
    if (!task && parent) {
        task = create_task(parent, update_route_marker, draw_route_marker,
                           init_route_marker, destroy_route_marker,
                           sizeof(RouteMarkerTask), TASK_ROUTE_MARKER, 0);
    }
    return task;
}

void init_route_marker(Task *task)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)task;

    marker->state = MARKER_IDLE;
    marker->position.x = 0;
    marker->position.y = 0.5F;
    marker->position.z = 0;
    marker->desired_rotation.x = 0;
    marker->rotation.x = 0;
    marker->desired_rotation.y = 0;
    marker->rotation.y = 0;
    marker->desired_rotation.z = 0;
    marker->rotation.z = 0;
    marker->frame = 0;
    marker->arrow = game_route_arrow;
    marker->motion = game_route_arrow_motion;
    marker->symbol_frame = 0;
    marker->symbol = 0;
    marker->symbol_motion = 0;
    marker->mode = MARKER_INACTIVE;
    marker->visible = 1;
    marker->transition = 0;
}

#if defined(JGR_EU) || defined(JGR_JP)
static inline void update_route_marker_pose(RouteMarkerTask *marker)
{
    /* @bug every mode passes: MARKER_SYMBOL is below MARKER_INACTIVE, and
     * every other mode differs from MARKER_SYMBOL */
    if (marker->mode < MARKER_INACTIVE || marker->mode != MARKER_SYMBOL) {
        position_route_marker(marker);
        turn_route_marker(marker);
    }
}
#endif

void update_route_marker(Task *task)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)task;

    switch (marker->state) {
    case MARKER_IDLE:
        break;
    case MARKER_ANIMATE:
#if defined(JGR_EU) || defined(JGR_JP)
        update_route_marker_pose(marker);
#else
        position_route_marker(marker);
        turn_route_marker(marker);
#endif
        marker->symbol_frame++;
        if (marker->symbol_motion &&
            marker->symbol_frame >= marker->symbol_motion->frames) {
            marker->symbol_motion = 0;
            marker->state = MARKER_HOLD;
        }
        break;
    case MARKER_HOLD:
#if defined(JGR_EU) || defined(JGR_JP)
        update_route_marker_pose(marker);
#else
        if (marker->mode < MARKER_INACTIVE) {
            position_route_marker(marker);
            turn_route_marker(marker);
            marker->symbol_frame++;
        }
#endif
        break;
    }
    marker->frame++;
    if (marker->frame >= marker->motion->frames) {
        marker->frame = 0;
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

void draw_route_marker(Task *task)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)task;
    find_task(TASK_CAMERA);
    if (marker->visible == 1) {
        njControl3D(0);
        if (marker->mode >= MARKER_INACTIVE) {
#ifdef NONMATCHING
            if (!port_is_midpoint()) {
                delete_task(task);
            }
#else
            delete_task(find_task(TASK_ROUTE_MARKER));
#endif
        } else {
            switch (marker->mode) {
            case MARKER_SYMBOL:
                draw_marker_symbol(marker, MARKER_X, SYMBOL_Y, SYMBOL_Z);
                break;
            case MARKER_ARROW:
                draw_marker_arrow(marker, MARKER_X, ARROW_Y, ARROW_Z);
                break;
            default:
                draw_marker_arrow(marker, MARKER_X, ARROW_Y, ARROW_Z);
                draw_marker_symbol(marker, MARKER_X, SYMBOL_Y, SYMBOL_Z);
                break;
            }
        }
    }
}

void destroy_route_marker(Task *task)
{
}
