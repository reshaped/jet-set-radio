#ifndef JGR_AREA_H
#define JGR_AREA_H

#include "stages/object_models.h"
#include "collision/body_model.h"
#include "stages/kogane/cells.h"
#include "stages/placements.h"

/* an invisible box or sphere collision body. a district links each prop of
 * a linked type placed inside an area to the area. a linked prop takes the
 * area's hits in place of its own */
typedef struct AreaTask AreaTask;

struct AreaTask {
    Task task;
    int reserved;
    Stage2Placement *placement; /* the placement create_area took */
    TaskPlacement *scaled; /* the placement create_scaled_area took */
    CollisionBody *body;
    CollisionModel *model;
    /* null until the body is hit. update_area registers the body only while
     * hits is null, so after a hit the body registers no more */
    Hit *hits;
    /* the model's box or sphere in world space, placed once at creation */
    BodyBox box;
    BoundingSphere sphere;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
};

/* 1 if point->position lies in the box or sphere of placement's area. 0
 * otherwise, as when placement has no area or the area has no body */
int area_contains_point(Stage2Placement *placement, Stage2Placement *point);
/* 1 if a sphere of radius 1 at point->position meets the box or sphere of
 * placement's area. 0 otherwise, as for area_contains_point */
int scaled_area_contains_point(TaskPlacement *placement, TaskPlacement *point);
/* create an area for placement, whose index selects its model in
 * stage_object_collision. that entry must not be null. create_area returns
 * null when no task ID is free. it also returns null for a model that is
 * neither a box nor a sphere. an area whose body couldn't be made contains
 * nothing. the caller stores the area in placement->task, which the area's
 * destructor clears */
Task *create_area(Task *parent, Stage2Placement *placement);
/* create_area for a scaled placement, but for a model of any shape. an
 * area that is neither a box nor a sphere contains nothing. a sphere keeps
 * the model's radius, and the scale moves only its center */
Task *create_scaled_area(Task *parent, TaskPlacement *placement);

void init_area(Task *task, void *arg);
void destroy_area(AreaTask *area);
void destroy_scaled_area(AreaTask *area);
void update_area(AreaTask *area);
void draw_area(Task *task);

#endif
