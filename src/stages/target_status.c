#include "task/stage.h"
#include "stage_targets.h"

#ifdef NONMATCHING
#define HAS_AREA(targets, index)                                               \
    ((unsigned)(index) < TARGET_AREA_COUNT && (targets) &&                     \
     (targets)->area[index])
#else
#define HAS_AREA(targets, index) ((targets) && (targets)->area[index])
#endif

/* update_stage_targets recounts the areas on one call in RECOUNT_PERIOD:
 * the call after which target_clock plus RECOUNT_PHASE divides evenly */
#define RECOUNT_PERIOD 4
#define RECOUNT_PHASE 2

void stop_target_area(Task *parent, unsigned area)
{
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);

    if (HAS_AREA(targets, area)) {
        delete_task(&targets->area[area]->task);
        targets->area[area] = 0;
    }
}

int update_stage_targets(Task *parent)
{
    TargetParent *targets;
    TargetArea *area;
    unsigned i, phase;
    int done;

    ++target_clock;
    phase = (target_clock + RECOUNT_PHASE) % RECOUNT_PERIOD;
    if (phase == 0) {
        switch (targets_finished) {
        case TARGETS_PENDING:
            targets = (TargetParent *)find_task(TASK_TARGETS);
            if (targets) {
                for (i = 0; i < TARGET_AREA_COUNT; ++i) {
                    area = targets->area[i];
                    if (area) {
                        area->completed = count_completed_targets(parent, i);
                        if (!area->complete) {
                            area->required_completed =
                                count_completed_required_targets(parent, i);
                            if (area->required_count ==
                                area->required_completed) {
                                area->complete = 1;
                            }
                        }
                    }
                }
                done = 1;
                for (i = 0; i < TARGET_AREA_COUNT; ++i) {
                    if (targets->area[i] && !targets->area[i]->complete) {
                        done = 0;
                    }
                }
                if (done) {
                    if (targets_complete) {
                        targets_complete(0);
                    }
                    ++targets_finished;
                }
            }
            break;
        case TARGETS_COMPLETE:
            break;
        }
        return targets_finished;
    }
    return phase;
}

#pragma opt_common_subs off
int target_class(int index, int *required, int *excluded)
{
    int kind = TARGET_OPTIONAL;

    if (required) {
        for (; *required >= 0; ++required) {
            if (index == *required) {
                kind = TARGET_REQUIRED;
            }
        }
    }
    if (excluded) {
        for (; *excluded >= 0; ++excluded) {
            if (index == *excluded) {
                kind = TARGET_EXCLUDED;
            }
        }
    }
    return kind;
}

int use_alternate_target(unsigned area, int index)
{
    int *list;

#ifdef NONMATCHING
    if (area >= TARGET_AREA_COUNT) {
        return 0;
    }
#endif
    if (stage_texture_group() && alternate_targets) {
        list = alternate_targets[area];
        if (list) {
            for (; *list >= 0; ++list) {
                if (index == *list) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

#pragma opt_common_subs reset
int count_targets(StageObject **list)
{
    int count = 0;

    if (list) {
        while (*list) {
            ++list;
            ++count;
        }
    }
    return count;
}

int count_completed_targets(Task *parent, unsigned area)
{
    TargetParent *targets;
    StageTarget *target;
    int count = 0;

    targets = (TargetParent *)find_task(TASK_TARGETS);
    if (HAS_AREA(targets, area)) {
        for (target = (StageTarget *)targets->area[area]->task.child; target;
             target = (StageTarget *)target->task.next) {
#ifdef NONMATCHING
            if (!target->state) {
                continue;
            }
#endif
            if (target->state->completed) {
                ++count;
            }
        }
    }
    return count;
}

int count_completed_required_targets(Task *parent, unsigned area)
{
    TargetParent *targets;
    StageTarget *target;
    int count = 0;

    targets = (TargetParent *)find_task(TASK_TARGETS);
    if (HAS_AREA(targets, area)) {
        for (target = (StageTarget *)targets->area[area]->task.child; target;
             target = (StageTarget *)target->task.next) {
#ifdef NONMATCHING
            if (!target->state) {
                continue;
            }
#endif
            if (target->state->completed && target->required) {
                ++count;
            }
        }
    }
    return count;
}

int required_target_total(Task *parent)
{
    int count = 0;
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);
    unsigned i;

    if (targets) {
        for (i = 0; i < TARGET_AREA_COUNT; ++i) {
            if (targets->area[i]) {
                count += targets->area[i]->required_count;
            }
        }
    }
    return count;
}

int stage_required_completed(Task *parent)
{
    int count = 0;
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);
    unsigned i;

    if (targets) {
        for (i = 0; i < TARGET_AREA_COUNT; ++i) {
            if (targets->area[i]) {
                count += targets->area[i]->required_completed;
            }
        }
    }
    return count;
}

int area_required_completed(Task *parent, int area)
{
    int count = 0;
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);

    if (HAS_AREA(targets, area)) {
        count = targets->area[area]->required_completed;
    }
    return count;
}

int stage_target_active(int area, int index)
{
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);
    StageTarget *target;

    if (HAS_AREA(targets, area)) {
        for (target = (StageTarget *)targets->area[area]->task.child; target;
             target = (StageTarget *)target->task.next) {
#ifdef NONMATCHING
            if (!target->state) {
                continue;
            }
#endif
            if (target->index == index && target->state->active) {
                return 1;
            }
        }
    }
    return 0;
}

StageTarget *required_target_at(int area, int index)
{
    TargetParent *targets;
    StageTarget *target;
    int count = 0;

    targets = (TargetParent *)find_task(TASK_TARGETS);
    if (HAS_AREA(targets, area)) {
        for (target = (StageTarget *)targets->area[area]->task.child; target;
             target = (StageTarget *)target->task.next) {
#ifdef NONMATCHING
            if (!target->state) {
                continue;
            }
#endif
            if (target->required) {
                if (index == count) {
                    return target;
                }
                ++count;
            }
        }
    }
    return 0;
}

void init_target_area(Task *task)
{
    (void)task;
}

void destroy_target_area(Task *task)
{
    release_task_id(task->id);
}

void update_target_area(Task *task)
{
    (void)task;
}
