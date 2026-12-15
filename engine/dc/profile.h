#ifndef DC_PROFILE_H
#define DC_PROFILE_H

#include "task/task.h"
#include "readout.h"

/* clear the totals, and time the task callbacks after this call if enabled */
void profile_reset(int enabled);
/* fill sample's steps and draws with the callbacks that took longest since
 * the last sample. each time is a mean per tick or per picture. it then clears
 * the totals */
void profile_sample(ReadoutSample *sample, unsigned ticks, unsigned pictures);

extern int profile_enabled;
void profile_time(TaskCallback call, Task *task, int draw);

/* call task's callback, timing it if profile_enabled. draw is 1 in the draw
 * pass and 0 in the update */
static inline void profile_call(TaskCallback call, Task *task, int draw)
{
    if (profile_enabled) {
        profile_time(call, task, draw);
    } else {
        call(task);
    }
}

#endif
