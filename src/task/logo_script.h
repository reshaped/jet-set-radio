#ifndef JGR_TASK_LOGO_SCRIPT_H
#define JGR_TASK_LOGO_SCRIPT_H

#include "task/create_call.h"
#include "task/stage.h"
#include "archives/requests.h"

/* scripts[row]. CodeWarrior's arm adds the row's offset to the table's
 * address as an unsigned long. it adds them in the original's order */
static inline TransitionStep *script_row(unsigned row, StagePair *scripts)
{
#ifdef __MWERKS__
    unsigned long offset = row * sizeof(*scripts);
    offset += (unsigned long)scripts;
    return (TransitionStep *)offset;
#else
    return scripts[row];
#endif
}

/* create a transition task under parent for scripts[row]. scripts must be a
 * local array of the caller, as TASK_LOCAL_ARG requires */
#define START_ROW_TRANSITION(parent, row, scripts)                             \
    START_TASK_WITH_ARG(                                                       \
        (parent), transition_update, transition_draw, transition_init,         \
        transition_destroy, sizeof(Transition), TASK_TRANSITION,               \
        script_row((row), (StagePair *)TASK_LOCAL_ARG(scripts)), 0)

#endif
