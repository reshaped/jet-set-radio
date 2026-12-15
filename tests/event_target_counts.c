#include <assert.h>
#include "stages/stage_events.h"
#include "stages/stage_targets.h"
#include "enemy/enemy_group.h"

extern int all_completed_event_targets, goal_completed_event_targets;
extern StageEvent **target_event_lists;

static Task enemies, objects;
static int have_enemies, have_objects;
static Task *deleted[2];
static int deletions;

Task *find_task(int id)
{
    assert(id == TASK_ENEMY_PARENT || id == TASK_EVENT_OBJECTS);
    if (id == TASK_ENEMY_PARENT) {
        return have_enemies ? &enemies : 0;
    }
    return have_objects ? &objects : 0;
}

void delete_task(Task *task)
{
    assert(deletions < 2);
    deleted[deletions++] = task;
}

int main(void)
{
    EnemyGroup group = {0}, linked_group = {0};
    TargetState target = {0};
    StageEvent first[] = {
        {.type = EVENT_SPAWN_ENEMY}, {.type = EVENT_SPAWN_LINKED_ENEMY}, {0}};
    StageEvent second[] = {{.type = EVENT_SPAWN_LINKED_ENEMY},
                           {.type = EVENT_START_SEQUENCE},
                           {.type = EVENT_START_SEQUENCE},
                           {0}};
    StageEvent *lists[] = {first, second, 0};

    all_completed_event_targets = 7;
    goal_completed_event_targets = 8;
    update_event_target_counts(0);
    assert(all_completed_event_targets == 7 &&
           goal_completed_event_targets == 8);

    target_event_lists = lists;
    group.flags = ENEMY_GROUP_EMPTY;
    first[0].data.enemy.task = &group.task;
    first[1].data.linked_enemy.task = &linked_group.task;
    first[1].data.linked_enemy.target = &target;
    first[1].data.linked_enemy.counts_for_goal = 1;
    target.spray_started = 1;
    second[0].data.linked_enemy.completed = 1;
    second[1].data.sequence.status = 1;
    second[2].data.sequence.status = 2;

    /* with neither task found, nothing is deleted and no sequence counts. a
     * linked event still copies its target's flags, and second[0], already
     * complete, counts */
    update_event_target_counts(0);
    assert(!deletions && first[1].data.linked_enemy.spray_started);
    assert(all_completed_event_targets == 1 &&
           goal_completed_event_targets == 0);

    /* with both tasks found, the empty group is deleted. first[1] completes
     * and counts for the goal, and so does the sequence at status 1 */
    have_enemies = have_objects = 1;
    target.completed = 1;
    update_event_target_counts(0);
    assert(deletions == 1 && deleted[0] == &group.task &&
           !first[0].data.enemy.task);
    assert(first[1].data.linked_enemy.completed &&
           first[1].data.linked_enemy.task == &linked_group.task);
    assert(all_completed_event_targets == 3 &&
           goal_completed_event_targets == 2);

    /* deleting the linked group also drops its target. the completion the
     * event copied still counts */
    linked_group.flags = ENEMY_GROUP_EMPTY;
    update_event_target_counts(0);
    assert(deletions == 2 && deleted[1] == &linked_group.task);
    assert(!first[1].data.linked_enemy.task &&
           !first[1].data.linked_enemy.target);
    assert(all_completed_event_targets == 3 &&
           goal_completed_event_targets == 2);
    return 0;
}
