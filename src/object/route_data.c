#include "object/route_guide.h"

signed char route_guide_frontier[2][ROUTE_FRONTIER_SIZE];
RouteGuide *route_guide;
signed char route_guide_path[ROUTE_PATH_SIZE];
int route_guide_active;

void set_route_guide_data(RouteGuideData *data)
{
    RouteNode *node;
    RouteTarget *target;

    if (!route_guide) {
        return;
    }
#ifdef NONMATCHING
    /* when the graph changes, the port forgets the old one's target and
     * path. it takes a graph without nodes or targets as none */
    if (!data || data->nodes != route_guide->nodes ||
        data->targets != route_guide->targets) {
        route_guide->flags &=
            ~(ROUTE_REACHED | ROUTE_TARGET_VISIBLE | ROUTE_AT_TARGET);
        route_guide->selected = -1;
        route_guide_selection = -1;
        route_guide_active = 0;
    }
    if (data && (!data->nodes || !data->targets)) {
        data = 0;
    }
#endif
    if (!data) {
        route_guide->nodes = 0;
        route_guide->links = 0;
        route_guide->targets = 0;
        route_guide->paths = 0;
        route_guide->node_count = 0;
        route_guide->target_count = 0;
        route_guide->flags &= ~ROUTE_GUIDING;
        route_guide->selected = -1;
        set_route_marker_mode(MARKER_DISMISS);
    } else {
        route_guide->nodes = data->nodes;
        route_guide->links = data->links;
        route_guide->targets = data->targets;
        route_guide->paths = data->paths;

        node = route_guide->nodes;
        route_guide->node_count = 0;
        while (node->radius_squared >= 0.0F) {
            ++node;
            ++route_guide->node_count;
        }

        target = route_guide->targets;
        route_guide->target_count = 0;
        while (target->type != ROUTE_TARGET_END) {
            ++target;
            ++route_guide->target_count;
        }
    }
}

void get_route_guide_selection(int *type, int *enemy_count, int *selected)
{
    *type = route_guide->enemy_type;
    *enemy_count = route_guide->enemy_count;
    *selected = route_guide->selected;
}

void init_route_guide(Task *task)
{
    RouteGuide *route = (RouteGuide *)task;
    route->flags = 0;
    route->requested = 0;
    route->state_ticks = 0;
    route->marker_ticks = 0;
    route->paths = 0;
    route->enemy_distance = ROUTE_REPORT_RANGE;
    route->selected = -1;
    route_guide_active = 0;
    route_guide = route;
}

void destroy_route_guide(Task *task)
{
    route_guide = 0;
}
