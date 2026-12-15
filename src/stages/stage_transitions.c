#include "task/attract_readiness.h"
#include "task/transition_tables.h"
#include "archives/requests.h"

StageSteps stage_primary_steps = {{
#include "content/stage_primary_steps.inc"
}};

StageSteps stage_secondary_steps = {{
#include "content/stage_secondary_steps.inc"
}};

StageGroups stage_group_index = {{
#include "content/stage_group_index.inc"
}};

StageChecks stage_attract_checks = {
    {stage1_area_status, stage2_area_status, stage3_area_status, 0, 0, 0, 0}};
