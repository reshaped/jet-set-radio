#pragma opt_common_subs off
#include "task/factories.h"
#include "object/route_guide.h"

/* the route guide's task, made under parent unless one exists */
Task *create_route_guide(Task *parent)
{
    Task *task = find_task(TASK_ROUTE_GUIDE);
    if (!task) {
        task = create_task(parent, update_route_guide, draw_route_guide,
                           init_route_guide, destroy_route_guide,
                           sizeof(RouteGuide), TASK_ROUTE_GUIDE, 0);
    }
    return task;
}
