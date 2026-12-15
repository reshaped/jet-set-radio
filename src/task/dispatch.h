#ifndef JGR_TASK_DISPATCH_H
#define JGR_TASK_DISPATCH_H

/* how the tree calls a task's update and draw callbacks. the port times each
 * call while its profiler is on */
#ifdef DREAMCAST
#include "profile.h"
#define CALL_UPDATE(call, task) profile_call(call, task, 0)
#define CALL_DRAW(call, task) profile_call(call, task, 1)
#else
#define CALL_UPDATE(call, task) call(task)
#define CALL_DRAW(call, task) call(task)
#endif

#endif
