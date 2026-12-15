#include "object/route_guide.h"

void nearest_route_nodes(RouteGuide *route, int *result)
{
    int i;
    RouteNode *node = route->nodes;
    RoutePosition *position = &route->position;
    RouteLink *link = route->links;
    float nearest = ROUTE_NEAREST_RANGE_SQ;

    for (i = 0; i < route->node_count; ++i, ++node) {
        float x = position->current.x - node->position.x;
        float z = position->current.z - node->position.z;
        float distance = x * x + z * z;
        if (distance <= node->radius_squared &&
            inside_route_area(position, node->points)) {
            result[0] = i;
            return;
        }
        if (nearest > distance) {
            result[0] = i;
            nearest = distance;
        }
    }

#ifdef NONMATCHING
    if (!link) {
        return;
    }
#endif
    for (i = 0; link->first >= 0; ++i, ++link) {
        float x = position->current.x - link->position.x;
        float z = position->current.z - link->position.z;
        if (x * x + z * z <= link->radius_squared &&
            inside_route_area(position, link->points)) {
            result[0] = link->first;
            result[1] = link->second;
            return;
        }
    }
}
