#include <assert.h>
#include "archives/buffers.h"
#include "motion/vector.h"
#include "object/route_guide.h"

unsigned char save_buffer[1024] __attribute__((aligned(4)));

float njDistanceP2P(Vec3 *a, Vec3 *b)
{
    return 1;
}

int inside_route_area(RoutePosition *position, Vec3 *points)
{
    return 0;
}

int crossed_route_area(RoutePosition *position, Vec3 *points)
{
    return 0;
}

int show_route_marker(int mode, float x, float y, float z)
{
    return 0;
}

int move_route_marker(float x, float y, float z)
{
    return 0;
}

static void expect_no_path(RouteGuide *route, int start)
{
    int node;
    update_route_path(route, start);
    assert(!get_route_node(route, &node) && node == -1);
    route->flags |= ROUTE_AT_TARGET;
    assert(!select_route_target(route));
    assert(!(route->flags & ROUTE_AT_TARGET));
}

int main(void)
{
    RouteNode nodes[2] = {0};
    RouteTarget target = {.node = 1};
    RouteEdge edge = {.node = 1, .distance = 1};
    RouteGuide route = {
        .node_count = 2, .target_count = 1, .nodes = nodes, .targets = &target};
    int node;

    nodes[0].edges = &edge;
    nodes[0].edge_count = 1;
    nodes[1].position.x = 50;
    update_route_path(&route, -1);
    assert(route_guide_selection == 1);
    assert(route_guide_path[0] == 1 && route_guide_path[1] == 0);
    assert(!get_route_node(&route, &node) && node == 1);

    update_route_path(&route, 1);
    select_route_target(&route);
    assert((route.flags & ROUTE_AT_TARGET) && route.selected == 0);
    nodes[1].target = -1;
    select_route_target(&route);
    assert(!(route.flags & ROUTE_AT_TARGET));

    nodes[0].edge_count = 0;
    expect_no_path(&route, 0);
    nodes[0].edge_count = 1;
    edge.node = -1;
    expect_no_path(&route, 0);
    edge.node = 2;
    expect_no_path(&route, 0);
    edge.node = 1;
    expect_no_path(&route, 2);
    target.node = 2;
    expect_no_path(&route, 0);
    target.node = 1;
    route.node_count = ROUTE_NODE_LIMIT + 1;
    update_route_path(&route, 0);
    assert(route_guide_path[0] == -1);
    return 0;
}
