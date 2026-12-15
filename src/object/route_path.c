#include "archives/buffers.h"
#include "motion/vector.h"
#include "motion/math.h"
#include "object/route_guide.h"

/* a node's state in the search. distance is -1 until the search reaches
 * the node. previous is the node it came from, and target the node's
 * target, or -1 */
typedef struct {
    float distance;
    short previous, target;
} RouteSearch;

static inline void clear_route_path(void)
{
    *(char *)route_guide_path = -1;
    route_guide_selection = 0;
}

void update_route_path(RouteGuide *route, int start)
{
    RouteSearch *search = (RouteSearch *)save_buffer;
    int i;
    int source[2];
    int id, current, next, count, done;
    float nearest;

    /* the port's arms fail the search on a malformed graph. they keep
     * it within the graph, the frontiers and the path. they also fail it on
     * a target index that RouteNode.target, a short, can't hold */
#ifdef NONMATCHING
    if (!route->nodes || !route->targets || !route->target_count ||
        !route->node_count || route->node_count > ROUTE_NODE_LIMIT) {
        clear_route_path();
        return;
    }
#endif
    for (i = 0; i < route->node_count; ++i) {
        search[i].distance = -1.0F;
        search[i].previous = -1;
        search[i].target = -1;
        route->nodes[i].target = -1;
    }
    for (i = 0; i < route->target_count; ++i) {
#ifdef NONMATCHING
        if (route->targets[i].node >= route->node_count || i > 32767) {
            clear_route_path();
            return;
        }
#endif
        search[route->targets[i].node].target = i;
        ROUTE_NODE_TARGET(route, route->targets[i].node) = i;
    }

    nearest = -1.0F;
    current = 0;
    next = 1;
    source[0] = source[1] = -1;
    if (start < 0) {
        nearest_route_nodes(route, source);
    } else {
        source[0] = start;
    }
#ifdef NONMATCHING
    if (source[0] < 0 || source[0] >= route->node_count ||
        source[1] >= route->node_count) {
        clear_route_path();
        return;
    }
#endif

    route_guide_frontier[0][0] = source[0];
    if (source[1] >= 0) {
        ((RouteSearch *)save_buffer)[source[0]].distance = njDistanceP2P(
            &ROUTE_NODE(route, source[0])->position, &route->position.current);
        ((RouteSearch *)save_buffer)[source[1]].distance = njDistanceP2P(
            &ROUTE_NODE(route, source[1])->position, &route->position.current);
        route_guide_frontier[0][1] = source[1];
        route_guide_frontier[0][2] = -1;
    } else {
        ((RouteSearch *)save_buffer)[source[0]].distance = 0.0F;
        route_guide_frontier[0][1] = -1;
    }

    for (;;) {
        count = 0;
        done = 0;
        for (i = 0; route_guide_frontier[current][i] >= 0; ++i) {
            int at = route_guide_frontier[current][i];
            RouteNode *node = ROUTE_NODE(route, at);
            if (search[at].target >= 0) {
                if (search[at].distance <= nearest) {
                    id = at;
                    done = 1;
                    break;
                }
#ifdef NONMATCHING
                if (count < ROUTE_FRONTIER_SIZE) {
                    route_guide_frontier[next][count++] = at;
                }
#else
                route_guide_frontier[next][count++] = at;
#endif
            } else {
                int j;
                RouteEdge *edge = node->edges;
#ifdef NONMATCHING
                if (node->edge_count && !edge) {
                    clear_route_path();
                    return;
                }
#endif
                for (j = 0; j < node->edge_count; ++j, ++edge) {
                    int dest = edge->node;
                    float distance = search[at].distance + edge->distance;
#ifdef NONMATCHING
                    if ((unsigned)dest >= route->node_count ||
                        edge->distance < 0 || !finite_float(distance)) {
                        clear_route_path();
                        return;
                    }
#endif
                    if (search[dest].distance < 0 ||
                        search[dest].distance > distance) {
                        search[dest].distance = distance;
                        search[dest].previous = at;
#ifdef NONMATCHING
                        if (count < ROUTE_FRONTIER_SIZE) {
                            route_guide_frontier[next][count++] = dest;
                        }
#else
                        route_guide_frontier[next][count++] = dest;
#endif
                    }
                }
            }
        }
        if (done) {
            break;
        }
        /* a full frontier has no room for its -1 */
        if (count <= 0 || count >= ROUTE_FRONTIER_SIZE) {
            clear_route_path();
            return;
        }
        route_guide_frontier[next][count] = -1;
        nearest = search[route_guide_frontier[next][0]].distance;
        for (i = 1; i < count; ++i) {
            RouteSearch *candidate = &search[route_guide_frontier[next][i]];
            if (nearest > candidate->distance) {
                nearest = candidate->distance;
            }
        }
        current = next;
        next = 1 - next;
    }

    /* the path runs back from the destination to the start. a search from a
     * link ends it with the end it reached, then the other end */
    for (i = 0;; ++i) {
#ifdef NONMATCHING
        if (i >= ROUTE_PATH_SIZE) {
            clear_route_path();
            return;
        }
#endif
        route_guide_path[i] = id;
        if (id == source[0]) {
            if (*(int *)&source[1] >= 0) {
#ifdef NONMATCHING
                if (i + 1 < ROUTE_PATH_SIZE) {
                    route_guide_path[++i] = source[1];
                }
#else
                route_guide_path[++i] = source[1];
#endif
            }
            route_guide_selection = i;
            return;
        }
        if (id == source[1]) {
#ifdef NONMATCHING
            if (i + 1 < ROUTE_PATH_SIZE) {
                route_guide_path[++i] = source[0];
            }
#else
            route_guide_path[++i] = source[0];
#endif
            route_guide_selection = i;
            return;
        }
        id = search[id].previous;
#ifdef NONMATCHING
        if (id < 0) {
            clear_route_path();
            return;
        }
#endif
    }
}
