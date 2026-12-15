#ifndef JGR_TASK_TRANSITION_CALL_H
#define JGR_TASK_TRANSITION_CALL_H

#include "task/transition.h"
#include "task/create_call.h"

/* CREATE_TRANSITION, with the arguments pushed as START_TASK_WITH_ARG
 * pushes them. script is LOCAL_STEPS of a local table plus a row's offset */
#define START_TRANSITION(parent, script)                                       \
    START_TASK_WITH_ARG(parent, transition_update, transition_draw,            \
                        transition_init, transition_destroy,                   \
                        sizeof(Transition), TASK_TRANSITION, script, 0)

#endif
