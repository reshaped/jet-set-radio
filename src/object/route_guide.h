#ifndef JGR_ROUTE_GUIDE_H
#define JGR_ROUTE_GUIDE_H

#include "task/task.h"
#include "motion/motion.h"
#include "object/route_marker.h"

typedef struct {
    int node;
    float distance;
} RouteEdge;

/* a node of a mission's route graph. the skater is in the node when
 * inside_route_area finds the skater in points. the skater's squared XZ
 * distance from position must also be at most radius_squared.
 * update_route_path sets target to the index of the node's target, or -1 */
typedef struct {
    Vec3 position;
    Vec3 points[4];
    float radius_squared;
    short target;
    unsigned short edge_count;
    RouteEdge *edges;
} RouteNode;

/* the stretch between nodes first and second. the skater is in it as in a
 * node */
typedef struct {
    Vec3 position;
    Vec3 points[4];
    float radius_squared;
    short first, second;
} RouteLink;

typedef struct {
    Vec3 position;
    Angles rotation;
    Vec3 scale;
} RouteMarker;

/* a RouteTarget's type: an area the skater enters, or the end of a list.
 * any other type is a line the skater crosses */
#define ROUTE_TARGET_AREA 0
#define ROUTE_TARGET_END -1

/* a place the guide leads to, at graph node node. the skater reaches an
 * area target when inside_route_area finds the skater in points. the skater
 * reaches any other target when crossed_route_area finds the skater's move
 * crossing points. draw_route_guide draws the markers while ROUTE_GUIDING is
 * set */
typedef struct {
    Vec3 position;
    int reserved[3];
    signed char type;
    unsigned char marker_count;
    unsigned char node;
    Vec3 points[4];
    RouteMarker *markers;
} RouteTarget;

/* a mission's graph. nodes end at one with a negative radius_squared, and
 * links at one with a negative first. targets end at one of type
 * ROUTE_TARGET_END. paths, unless null, is a model draw_route_guide draws
 * with the markers */
typedef struct RouteGuideData {
    RouteNode *nodes;
    RouteLink *links;
    RouteTarget *targets;
    Model *paths;
} RouteGuideData;

typedef struct {
    Vec3 current;
    Vec3 previous;
} RoutePosition;

typedef struct {
    Task task;
    unsigned flags;
    int requested;
    /* ticks since ROUTE_REACHED or ROUTE_GUIDING was last set, and ticks
     * the marker has shown while guiding */
    short state_ticks, marker_ticks;
    int selected; /* the selected target's index, or -1 */
    RoutePosition position;
    int reserved;
    int marker_mode; /* route_marker_mode() as of this tick */
    /* the type and count of the last report the guide took */
    unsigned short enemy_type, enemy_count;
    /* that report's distance, until update_route_guide resets it to
     * ROUTE_REPORT_RANGE */
    float enemy_distance;
    unsigned short node_count, target_count;
    RouteNode *nodes;
    RouteLink *links;
    RouteTarget *targets;
    Model *paths;
    int frame;
} RouteGuide;

/* the original's macros spell i * sizeof as shifts and adds. the shifts fit
 * the SH-4's sizes, 72 bytes for a RouteNode and 80 for a RouteTarget. the
 * port's macros index the arrays, since its wider pointers can change both
 * sizes */
#if defined(__MWERKS__)
#define ROUTE_NODE_TARGET(route, i)                                            \
    (*(short *)((char *)&(route)->nodes->target + ROUTE_NODE_OFFSET(i)))
#define ROUTE_NODE_OFFSET(i) ((((i) << 3) + (unsigned)(i)) << 3)
#define ROUTE_NODE(route, i)                                                   \
    ((RouteNode *)((char *)(route)->nodes + ROUTE_NODE_OFFSET(i)))
#define ROUTE_TARGET(route, i)                                                 \
    ((RouteTarget *)((char *)(route)->targets +                                \
                     ((((i) << 2) + (unsigned)(i)) << 4)))
#else
#define ROUTE_NODE_TARGET(route, i) ((route)->nodes[i].target)
#define ROUTE_NODE(route, i) (&(route)->nodes[i])
#define ROUTE_TARGET(route, i) (&(route)->targets[i])
#endif

enum {
    /* the skater entered or crossed a target, and select_route_target
     * selected it. the flag clears after 5 seconds, but not while the skater
     * stays inside an area target */
    ROUTE_REACHED = 1,
    /* a report set it. the flag clears when the skater reaches a target or
     * the guide loses its graph. from 30 seconds after the report that set
     * it, it also clears at a tick without a report */
    ROUTE_GUIDING = 2,
    /* draw_route_guide found the selected target in view */
    ROUTE_TARGET_VISIBLE = 4,
    ROUTE_AT_TARGET = 8, /* the path's next stop is the selected target */
    ROUTE_FRONTIER_SIZE = 16,
    ROUTE_PATH_SIZE = 36,
    /* the frontiers and the path hold node indices in signed chars */
    ROUTE_NODE_LIMIT = 128
};

/* the guide task, or null */
extern RouteGuide *route_guide;
/* 1 while the guide holds ROUTE_REACHED. destroying the guide leaves it as
 * it was */
extern int route_guide_active;
/* route_guide_path holds node indices from the destination's at 0 to the
 * skater's at route_guide_selection. a selection of -1 asks for a search */
extern int route_guide_selection;
/* the search's two frontiers, each a list of node indices ending at -1 */
extern signed char route_guide_frontier[2][ROUTE_FRONTIER_SIZE];
extern signed char route_guide_path[ROUTE_PATH_SIZE];

void init_route_guide(Task *task);
void update_route_guide(Task *task);
void draw_route_guide(Task *task);
void destroy_route_guide(Task *task);
/* give the guide a mission's graph. null data takes the graph away, stops
 * guiding, selects no target and dismisses the marker. it leaves
 * ROUTE_REACHED and route_guide_active as they were, and update_route_guide
 * clears neither while the guide has no graph. the port clears both whenever
 * the graph changes, and takes a graph without nodes or targets as null.
 * without a guide the call does nothing */
void set_route_guide_data(RouteGuideData *data);
/* the guide's enemy_type, enemy_count and selected. the guide must exist */
void get_route_guide_selection(int *type, int *enemy_count, int *selected);
int select_route_target(RouteGuide *route);
int get_route_node(RouteGuide *route, int *node);
/* whether position->current lies in XZ inside the triangle of points[0] to
 * points[2] or that of points[1] to points[3]. where points[0].y and
 * points[1].y differ, its y must also lie from the first up to the second */
int inside_route_area(RoutePosition *position, Vec3 *points);
/* whether the move from position->previous to current crosses the segment
 * from points[0] to points[1] in XZ. the crossing counts only if the
 * segment's cross product with the move has y >= 0. current's y must
 * lie in the range inside_route_area takes from points */
int crossed_route_area(RoutePosition *position, Vec3 *points);

#define ROUTE_NEAREST_RANGE_SQ 100000.0F

/* set result[0] to the first node the skater is in. failing that, set
 * result[0] and result[1] to the ends of the first link the skater is in.
 * failing both, set result[0] to the nearest node whose squared XZ distance
 * is below ROUTE_NEAREST_RANGE_SQ. a result nothing sets keeps its value */
void nearest_route_nodes(RouteGuide *route, int *result);
/* search the graph for a node with a target, from node start. a negative
 * start searches from the nodes nearest_route_nodes gives. the path goes to
 * route_guide_path and route_guide_selection. a failed search writes -1 to
 * route_guide_path[0] and 0 to the selection. the search also sets each
 * node's target. it overwrites the start of the archive buffer save_buffer
 * with 8 bytes of state for each node */
void update_route_path(RouteGuide *route, int start);

#define ROUTE_REPORT_RANGE 10000.0F

/* report an enemy group of type and count, distance away. the guide takes
 * a report nearer than ROUTE_REPORT_RANGE and than any it took since its
 * last update. a report it takes starts it guiding or keeps it guiding. it
 * takes none while ROUTE_REACHED is set, and without a guide the call does
 * nothing */
void report_enemy_distance(unsigned type, int count, float distance);

#endif
