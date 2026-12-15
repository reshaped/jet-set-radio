#ifndef JGR_OPENING_H
#define JGR_OPENING_H

#include "task/task.h"

typedef struct {
    Task task;
    int state;
} Opening;

/* 1 at the start, and 0 once a missing-card warning is dismissed or times
 * out */
extern int opening_checks_space;
/* the save file the free-space check looks for on each card */
extern char opening_save_name[20];

/* the opening task runs the controller, missing-card and free-space warnings
 * in turn, each as a child task. it skips the last unless
 * opening_checks_space is 1 */
void opening_init(Task *task);
void opening_destroy(Task *task);
void opening_update(Task *task);
void opening_draw(Task *task);

#endif
