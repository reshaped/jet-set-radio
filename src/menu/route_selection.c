#include "object/route_guide.h"

/* select the target the skater reaches, and return nonzero. a
 * ROUTE_TARGET_AREA target is an area to stand in, and any other a line to
 * cross. until the skater reaches one, it returns 0, and the route marker
 * moves to the path's next node. at the path's last node, the marker moves
 * to that node's target, which is selected with ROUTE_AT_TARGET set */
int select_route_target(RouteGuide *route)
{
    int i, node;
    int inside = 0;
    int offset;
    Vec3 *position;

#ifdef NONMATCHING
    if (!route->nodes || !route->targets || !route->node_count ||
        !route->target_count) {
        route->flags &= ~ROUTE_AT_TARGET;
        return 0;
    }
#endif
    for (i = 0, offset = 0; i < route->target_count;
         offset += sizeof(RouteTarget), ++i) {
        RouteTarget *target = (RouteTarget *)((char *)route->targets + offset);
        if (target->type == ROUTE_TARGET_AREA) {
            inside = inside_route_area(&route->position, target->points);
        } else {
            inside = crossed_route_area(&route->position, target->points);
        }
        if (inside) {
            route->selected = i;
            return inside;
        }
    }

    if (get_route_node(route, &node)) {
        int selected = ROUTE_NODE_TARGET(route, node);
#ifdef NONMATCHING
        if ((unsigned)selected >= route->target_count) {
            route->flags &= ~ROUTE_AT_TARGET;
            return 0;
        }
#endif
        position = &ROUTE_TARGET(route, selected)->position;
        route->selected = selected;
        route->flags |= ROUTE_AT_TARGET;
    } else {
        if (node < 0 || node >= route->node_count) {
            route->flags &= ~ROUTE_AT_TARGET;
            return 0;
        }
        position = &ROUTE_NODE(route, node)->position;
        route->flags &= ~ROUTE_AT_TARGET;
    }
    /* marker_mode holds route_marker_mode's result. -1 means no marker, so this
     * shows one. 0 is MARKER_DEFAULT, which this leaves alone */
    if (route->marker_mode) {
        if (route->marker_mode == -1) {
            show_route_marker(MARKER_GUIDE, position->x, position->y,
                              position->z);
        } else {
            move_route_marker(position->x, position->y, position->z);
        }
    }
    return inside;
}

/* follow the skater along route_guide_path. it returns 0 with the next node
 * in *result. in the path's last node, it returns 1 with that node. stepping
 * into a node off the path, or a negative route_guide_selection, searches
 * again */
int get_route_node(RouteGuide *route, int *result)
{
#ifdef NONMATCHING
    if (!route->nodes || route->node_count > ROUTE_NODE_LIMIT) {
        *result = -1;
        return 0;
    }
    if (route_guide_selection >= ROUTE_PATH_SIZE) {
        route_guide_selection = -1;
    }
#endif
    if (route_guide_selection >= 0) {
        RouteNode *node = route->nodes;
        int i;
        RoutePosition *position = &route->position;

        for (i = 0; i < route->node_count; ++i, ++node) {
            float x = position->current.x - node->position.x;
            float z = position->current.z - node->position.z;
            if (x * x + z * z <= node->radius_squared &&
                inside_route_area(position, node->points)) {
                break;
            }
        }
        if (i != route->node_count &&
            i != route_guide_path[route_guide_selection]) {
            if (route_guide_selection &&
                route_guide_path[route_guide_selection - 1] == i) {
                --route_guide_selection;
            } else {
                update_route_path(route, i);
            }
        }
    } else if (route_guide_selection < 0) {
        update_route_path(route, -1);
    }

#ifdef NONMATCHING
    if ((unsigned)route_guide_selection >= ROUTE_PATH_SIZE ||
        (unsigned)route_guide_path[route_guide_selection] >=
            route->node_count) {
        *result = -1;
        return 0;
    }
#endif
    if (!route_guide_selection) {
        *result = route_guide_path[route_guide_selection];
        return 1;
    }
    *result = route_guide_path[route_guide_selection - 1];
    return 0;
}
