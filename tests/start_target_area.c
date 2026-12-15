#include <assert.h>
#include "stages/stage_targets.h"

void start_target_area(Task *, StageObject ***, int **, int **, unsigned);

static TargetParent root;
static TargetArea area;
static StageTarget children[4];
static StageObject objects[4];
static StageObject *list[] = {objects, objects + 1, objects + 2, objects + 3,
                              0};
static int required[] = {0, 1, 2, -1}, excluded[] = {1, -1};
static int available, lookups, attempts, fail_at, areas, created;

void init_target_area(Task *task)
{
    (void)task;
}
void destroy_target_area(Task *task)
{
    (void)task;
}
void update_target_area(Task *task)
{
    (void)task;
}
void destroy_stage_target(Task *task)
{
    (void)task;
}
void update_stage_target(Task *task)
{
    (void)task;
}
void draw_stage_target(Task *task)
{
    (void)task;
}
void init_stage_target(Task *task, void *arg)
{
    (void)task;
    (void)arg;
}
void init_alternate_target(Task *task, void *arg)
{
    (void)task;
    (void)arg;
}

int count_targets(StageObject **items)
{
    int n = 0;
    while (items[n]) {
        ++n;
    }
    return n;
}

Task *find_task(int id)
{
    assert(id == TASK_TARGETS);
    ++lookups;
    return available ? &root.task : 0;
}

int reserve_task_id(unsigned first, unsigned last)
{
    assert(first == TASK_SHARED_FIRST && last == TASK_SHARED_LAST);
    ++attempts;
    return attempts == fail_at ? -1 : 1700 + attempts;
}

int target_class(int index, int *needs, int *skip)
{
    if (!needs) {
        assert(!skip);
        return 0;
    }
    assert(needs == required && skip == excluded);
    return index == 1 ? 2 : index < 3;
}

int use_alternate_target(unsigned number, int index)
{
    assert(number == 2);
    return index == 3;
}

Task *create_task(Task *parent, TaskCallback update, TaskCallback draw,
                  TaskCallback init, TaskCallback destroy, unsigned size,
                  int id, unsigned flags)
{
    assert(parent == &root.task && update == update_target_area && !draw);
    assert(init == init_target_area && destroy == destroy_target_area &&
           !flags);
    assert(size == sizeof(area) && id == 1700 + attempts);
    ++areas;
    return &area.task;
}

Task *create_task_with_arg(Task *parent, TaskCallback update, TaskCallback draw,
                           TaskInit init, TaskCallback destroy, unsigned size,
                           int id, void *arg, unsigned flags)
{
    StageTarget *child;
    assert(parent == &area.task && update == update_stage_target &&
           draw == draw_stage_target);
    assert(init ==
           (arg == objects + 3 ? init_alternate_target : init_stage_target));
    assert(destroy == destroy_stage_target && size == sizeof(StageTarget));
    assert(id == 1700 + attempts && flags == TASK_WHEN_BUSY && created < 4);
    child = &children[created++];
    child->object = arg;
    child->index = child->required = -1;
    return &child->task;
}

int main(void)
{
    Task parent = {0};
    StageObject *empty[] = {0};
    StageObject **lists[3] = {0, empty, list};
    int *needs[3] = {0, 0, required}, *skip[3] = {0, 0, excluded};
    int i;

    start_target_area(&parent, 0, 0, 0, 2);
    start_target_area(&parent, lists, 0, 0, 0);
    start_target_area(&parent, lists, 0, 0, 1);
    assert(!lookups);
    start_target_area(&parent, lists, 0, 0, 2);
    assert(lookups == 1 && !attempts);
    available = fail_at = 1;
    start_target_area(&parent, lists, 0, 0, 2);
    assert(attempts == 1 && !areas && !created);

    /* target_class requires objects 0 and 2. it excludes object 1. the third
     * reservation, object 2's, fails, so the area requires only object 0 */
    attempts = 0;
    fail_at = 3;
    start_target_area(&parent, lists, needs, skip, 2);
    assert(root.area[2] == &area && areas == 1 && created == 2 &&
           attempts == 4);
    assert(children[0].object == list[0] && children[0].index == 0 &&
           children[0].required == 1);
    assert(children[1].object == list[3] && children[1].index == 3 &&
           !children[1].required);
    assert(area.objects == list && area.required == required &&
           area.count == 4);
    assert(area.required_count == 1 && !area.complete);

    created = 0;
    area.completed = area.required_completed = 1;
    start_target_area(&parent, lists, 0, 0, 2);
    assert(areas == 1 && created == 4 && attempts == 8);
    assert(!area.required && !area.required_count && area.complete == 1);
    assert(!area.completed && !area.required_completed);
    for (i = 0; i < 4; ++i) {
        assert(children[i].object == list[i] && children[i].index == i &&
               !children[i].required);
    }
    return 0;
}
