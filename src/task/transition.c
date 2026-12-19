#include "ninja_memory.h"
#include "task/transition_private.h"
#include "game.h"

/* the most calls of process_transition one update makes, while
 * TASK_LOADING runs or the display is off. it stops early once the task
 * deletes itself. any other update makes one call */
#define MOST_CALLS_PER_UPDATE 20

void transition_init(Task *base, void *arg)
{
    Transition *task = (Transition *)base;
    TransitionStep *p = arg;
    int n = 0;
#ifdef NONMATCHING
    if (!p) {
        delete_task(&task->task);
        return;
    }
    while (n < TRANSITION_LIMIT && p->command != TRANSITION_END) {
        ++n;
        ++p;
    }
#else
    while (p->command != TRANSITION_END) {
        ++n;
        ++p;
    }
#endif
    if (!n) {
        delete_task(&task->task);
        return;
    }
    if (++n < TRANSITION_LIMIT) {
        task->script = task->steps;
    } else {
        for (;;) {
        }
    }
    njMemCopy(task->script, arg, n * sizeof(TransitionStep));
    setup_transition(task);
    ++task->index;
    /* acquire_transition replaces the state at once, so no update starts at
     * TRANSITION_RESET */
    task->state = TRANSITION_RESET;
    acquire_transition(task);
    task->override_bank = 0;
    task->ticks = 0;
}

#define TRANSITION(task) ((Transition *)(task))

void transition_single_init(Task *task, void *arg)
{
    TransitionStep *p;
    TRANSITION(task)->script = TRANSITION(task)->steps;
    p = TRANSITION(task)->script;
    p[0].command = LOAD_ENEMY;
    p[0].value = (int)(long)arg;
    p[1].command = TRANSITION_END;
    setup_transition(TRANSITION(task));
    TRANSITION(task)->state = TRANSITION_RESET;
    acquire_transition(TRANSITION(task));
    TRANSITION(task)->override_bank = 0;
    TRANSITION(task)->ticks = 0;
}

void transition_list_init(Task *task, void *arg)
{
    TRANSITION(task)->script = TRANSITION(task)->steps;
    TRANSITION(task)->reads = arg;
    TRANSITION(task)->script[1].command = TRANSITION_END;
    TRANSITION(task)->state = TRANSITION_RESET;
    acquire_transition(TRANSITION(task));
    TRANSITION(task)->override_bank = 0;
    TRANSITION(task)->ticks = 0;
}

void transition_destroy(Task *task)
{
    release_transition(TRANSITION(task));
}

void transition_update(Task *task)
{
    Task *loading = find_task(TASK_LOADING);
    long i; /* as wide as an int on the SH-4 */
    if (!display_enabled || loading) {
        for (i = 0; i < MOST_CALLS_PER_UPDATE; ++i) {
            process_transition(TRANSITION(task));
            if (task->flags & TASK_DELETE) {
                break;
            }
#ifdef NONMATCHING
            /* Let the disc and sound servers run before another attempt. */
            if (TRANSITION(task)->state == TRANSITION_OPEN &&
                TRANSITION(task)->slot->retries) {
                break;
            }
#endif
        }
    } else {
        process_transition(TRANSITION(task));
    }
}
