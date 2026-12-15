#include "stages/view.h"
#include "object/area.h"
#include "motion/vector.h"
#include "collision/bodies.h"

#define HIT_DISTANCE_SQ 2500.0F

int area_contains_point(Stage2Placement *placement, Stage2Placement *point)
{
    AreaTask *area = (AreaTask *)placement->task;
    if (area && area->body && area->model) {
        if (area->model->type == SHAPE_BOX) {
            if (point_in_body_box(&area->box, &point->position)) {
                return 1;
            }
        } else if (area->model->type == SHAPE_SPHERE) {
            if (point_in_body_sphere(&area->sphere, &point->position)) {
                return 1;
            }
        }
    }
    return 0;
}

int scaled_area_contains_point(TaskPlacement *placement, TaskPlacement *point)
{
    AreaTask *area = (AreaTask *)placement->task;
    BoundingSphere sphere;
    sphere.center.x = point->position.x;
    sphere.center.y = point->position.y;
    sphere.center.z = point->position.z;
    sphere.radius = 1;
    if (area && area->body && area->model) {
        if (area->model->type == SHAPE_BOX) {
            if (njCollisionCheckBS(&area->box, &sphere)) {
                return 1;
            }
        } else if (area->model->type == SHAPE_SPHERE) {
            if (njCollisionCheckSS(&area->sphere, &sphere)) {
                return 1;
            }
        }
    }
    return 0;
}

/* the constructors build with common subexpressions off, so each read of
 * area->model loads it again. so does each read of a stage_object_collision
 * entry */
#pragma opt_common_subs off

static inline void finish_area_transform(AreaTask *area)
{
    if (area->model->type == SHAPE_BOX) {
        njCalcPoints(0, area->model->shape, area->box.corners, 8);
    } else if (area->model->type == SHAPE_SPHERE) {
        njCalcPoint(0, area->model->shape, &area->sphere.center);
        area->sphere.radius = ((BoundingSphere *)area->model->shape)->radius;
    }
    njPopMatrixEx();
}

static inline void start_area_transform(AreaTask *area)
{
    njPushMatrixEx();
    njTranslateEx(&area->position);
    njRotateEx(&area->rotation, 0);
    njScaleEx(&area->scale);
}

Task *create_area(Task *parent, Stage2Placement *placement)
{
    AreaTask *area = 0;
    int model = placement->index;
    int id;

    if (stage_object_collision[model]->type != SHAPE_BOX &&
        stage_object_collision[model]->type != SHAPE_SPHERE) {
        return (Task *)area;
    }
    id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        area = (AreaTask *)create_task_with_arg(
            parent, (TaskCallback)update_area, draw_area, init_area,
            (TaskCallback)destroy_area, sizeof(AreaTask), id, 0, 0);
        if (area) {
            area->position = placement->position;
            area->rotation.x = placement->rotation.x;
            area->rotation.y = placement->rotation.y;
            area->rotation.z = placement->rotation.z;
            area->scale.x = 1;
            area->scale.y = 1;
            area->scale.z = 1;
            area->model = stage_object_collision[model];
            start_area_transform(area);
            area->body = create_body(16, 1, 0, area->model);
            finish_area_transform(area);
            area->placement = placement;
        }
    }
    return (Task *)area;
}

/* the stage_object_collision entry at a byte offset. create_scaled_area
 * computes the offset once, and reads the entry through it on both sides
 * of the matrix calls */
static inline CollisionModel *area_model(unsigned offset)
{
    return *(CollisionModel **)((char *)stage_object_collision + offset);
}

Task *create_scaled_area(Task *parent, TaskPlacement *placement)
{
    unsigned offset;
    AreaTask *area = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        area = (AreaTask *)create_task_with_arg(
            parent, (TaskCallback)update_area, draw_area, init_area,
            (TaskCallback)destroy_scaled_area, sizeof(AreaTask), id, 0, 0);
        if (area) {
            offset = placement->index * sizeof(*stage_object_collision);
            area->position = placement->position;
            area->rotation.x = placement->rotation.x;
            area->rotation.y = placement->rotation.y;
            area->rotation.z = placement->rotation.z;
            area->scale.x = placement->scale.x;
            area->scale.y = placement->scale.y;
            area->scale.z = placement->scale.z;
            area->model = area_model(offset);
            start_area_transform(area);
            area->body = create_body(16, 1, 0, area_model(offset));
            finish_area_transform(area);
            area->scaled = placement;
        }
    }
    return (Task *)area;
}

#pragma opt_common_subs reset

void init_area(Task *task, void *arg)
{
}

void destroy_area(AreaTask *area)
{
    if (area->body) {
        free_body(area->body);
    }
    release_task_id(area->task.id);
    area->placement->task = 0;
}

void destroy_scaled_area(AreaTask *area)
{
    if (area->body) {
        free_body(area->body);
    }
    release_task_id(area->task.id);
    area->scaled->task = 0;
}

void update_area(AreaTask *area)
{
    if (!area->hits && area->body) {
        if (stage_reference_distance_sq(&area->position) < HIT_DISTANCE_SQ) {
            register_body(area->body, &area->hits, area->task.id);
        } else {
            area->hits = 0;
        }
    }
    area->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(area->task.matrix));
}

void draw_area(Task *task)
{
}
