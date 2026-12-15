#include "task/stage.h"
#include "stage_targets.h"

unsigned target_clock;
int target_status[TARGET_GROUP_COUNT];
TaskCallback targets_complete;
int targets_finished;
int **alternate_targets, **excluded_targets, **required_targets;
StageObject ***stage_targets;

void init_stage_targets(Task *parent, TaskCallback complete,
                        StageObject ***objects)
{
    int i;

    targets_finished = TARGETS_PENDING;
    for (i = 0; i < TARGET_GROUP_COUNT; ++i) {
        target_status[i] = 0;
    }
    targets_complete = complete;
    stage_targets = objects;
    required_targets = stage_required_targets();
    excluded_targets = stage_excluded_targets();
    alternate_targets = stage_alternate_targets();
}

void stop_stage_targets(Task *parent)
{
    stop_target_areas(parent);
}

void clear_stage_targets(Task *parent)
{
    TargetParent *targets = (TargetParent *)find_task(TASK_TARGETS);

    if (targets) {
        targets->area[0] = 0;
        targets->area[1] = 0;
        targets->area[2] = 0;
        targets->area[3] = 0;
        targets->area[4] = 0;
        targets->area[5] = 0;
    }
    stage_targets = 0;
    required_targets = 0;
    excluded_targets = 0;
    alternate_targets = 0;
}

void start_stage_targets(Task *parent)
{
    unsigned i;
    StageObject ***objects;
    int **required, **excluded;

    get_play_state();
    objects = stage_targets;
    required = required_targets;
    excluded = excluded_targets;
    for (i = 0; i < TARGET_AREA_COUNT; ++i) {
        start_target_area(parent, objects, required, excluded, i);
    }
}

void stop_target_areas(Task *parent)
{
    unsigned i;

    for (i = 0; i < TARGET_AREA_COUNT; ++i) {
        stop_target_area(parent, i);
    }
}
