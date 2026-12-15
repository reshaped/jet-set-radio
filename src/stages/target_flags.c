#include "stages/stage_targets.h"

void mark_target_complete(int group)
{
#ifdef NONMATCHING
    if ((unsigned)group >= TARGET_GROUP_COUNT) {
        return;
    }
#endif
    target_status[group] = 1;
}

int has_completed_target(int group)
{
#ifdef NONMATCHING
    if ((unsigned)group >= TARGET_GROUP_COUNT) {
        return 0;
    }
#endif
    return target_status[group];
}
