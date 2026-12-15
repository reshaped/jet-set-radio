#ifndef JGR_DEMO_ENDING_H
#define JGR_DEMO_ENDING_H

#include "event/demo_transitions.h"

enum EndingState {
    ENDING_START = 0,
    ENDING_FIRST_DEMO = 1,
    ENDING_REPLAY = 2,
    ENDING_LAST_DEMO = 3,
    ENDING_SAVE = 4,
    ENDING_FINISH = 5
};

enum EndingDemoStep {
    ENDING_DEMO_LOAD = 0,
    ENDING_DEMO_PLAY = 1,
    ENDING_DEMO_WAIT = 2,
    ENDING_DEMO_RELEASE = 3,
    ENDING_DEMO_FINISH = 4
};

/* state is an EndingState, and step the step within it, which
 * set_ending_state starts at 0. both demo states count their steps in
 * EndingDemoStep */
typedef struct {
    Task task;
    int state, step;
} DemoEnding;

void set_ending_state(DemoEnding *, int state);
void ending_replay(DemoEnding *);
void ending_last_demo(DemoEnding *);
void ending_save_prompt(DemoEnding *);

#endif
