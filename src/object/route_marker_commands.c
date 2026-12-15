#include "object/route_marker.h"

int show_route_marker(int mode, float x, float y, float z)
{
    RouteMarkerTask *marker;
#ifdef NONMATCHING
    if (mode < 0 || mode > MARKER_DISMISS) {
#else
    if (mode > MARKER_DISMISS) {
#endif
        return 0;
    }
    marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    if (!marker) {
        marker =
            (RouteMarkerTask *)create_route_marker(find_task(TASK_STAGE_RUN));
        if (!marker) {
            return 0;
        }
    }

    marker->position.x = x;
    marker->position.y = y;
    marker->position.z = z;
    marker->symbol_frame = 0;
    marker->mode = mode;
    if (mode == MARKER_DEFAULT) {
        marker->symbol = game_route_symbol;
        marker->symbol_motion = game_route_symbol_motion;
    } else {
        if (route_marker_models[mode]) {
            marker->symbol = *route_marker_models[mode];
        } else {
            marker->symbol = 0;
        }
        if (route_marker_motions[mode]) {
            marker->symbol_motion = *route_marker_motions[mode];
        } else {
            marker->symbol_motion = 0;
        }
    }
    marker->state = MARKER_ANIMATE;
    return 1;
}

int set_route_marker_mode(int mode)
{
    RouteMarkerTask *marker;
#ifdef NONMATCHING
    if (mode < 0 || mode > MARKER_DISMISS) {
#else
    if (mode > MARKER_DISMISS) {
#endif
        return 0;
    }
    marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    if (!marker) {
        return 0;
    }
    marker->mode = mode;
    if (mode == MARKER_DEFAULT) {
        marker->symbol = game_route_symbol;
        marker->symbol_motion = game_route_symbol_motion;
    } else {
        if (route_marker_models[mode]) {
            marker->symbol = *route_marker_models[mode];
        }
        if (route_marker_motions[mode]) {
            marker->symbol_motion = *route_marker_motions[mode];
        }
    }
    marker->symbol_frame = 0;
    marker->state = MARKER_ANIMATE;
    return 1;
}

int route_marker_mode(void)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    return !marker ? -1 : marker->mode;
}

int move_route_marker(float x, float y, float z)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    if (!marker) {
        return 0;
    }
    marker->position.x = x;
    marker->position.y = y;
    marker->position.z = z;
    return 1;
}

int set_route_marker_transition(int transition)
{
    RouteMarkerTask *marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    if (!marker) {
        return 0;
    }
    marker->transition = transition;
    return 1;
}
