#ifndef JGR_ATTRACT_H
#define JGR_ATTRACT_H

#include "task/task.h"

typedef struct {
    Task task;
    unsigned ticks;
    int visible;
} AttractTask;

enum TitleState {
    TITLE_INIT = 0,
    TITLE_FADE_IN = 1,
    TITLE_INTRO = 3,
    TITLE_WAIT_START = 4,
    TITLE_MENU = 5,
    TITLE_SCROLL_DOWN = 6,
    TITLE_SCROLL_UP = 7,
    TITLE_EXIT = 8,
    TITLE_FADE_OUT = 9,
    TITLE_DONE = 10
};

typedef struct {
    Task task;
    int state;
    float frame, speed, start, end;
    int animation, timer, show_prompt, selection, show_menu, delay;
    float scroll;
} TitleTask;

/* 1 from init_demo_play, which starts a play task replaying a recording,
 * until init_play_task or init_stage_preview clears it */
extern int attract_playback;

/* the attract sequence plays each recording at REPLAY_BUFFER in a play
 * task of its own. each play task starts once the one before it has ended.
 * arg is the SceneSelection the play tasks read. at REPLAY_END the
 * sequence clears the selection's replay_status and deletes itself.
 * REPLAY_BUFFER must hold the recordings until then. a recording's input
 * task stops drawing when its input runs out, by clearing display_enabled.
 * the sequence sets it again however it ends */
void init_attract_sequence(Task *, void *);
void update_attract_sequence(Task *);
void draw_attract_sequence(Task *);
void destroy_attract_sequence(Task *);
/* arg is the TitleState to start in. TITLE_INIT plays the intro, and any
 * other state skips it */
void init_title(Task *, void *);
void update_title(Task *);
void draw_title(Task *);

/* the attract task creates the attract sequence and a title task. arg, a
 * SceneSelection, goes on to the sequence. the task ends when the
 * sequence does, and sets TASK_LOGO as the scene's next task. while no
 * title task runs, it draws its label and blinking prompt. START then
 * creates the title again, at TITLE_WAIT_START */
void update_attract(AttractTask *task);
void draw_attract(AttractTask *task);
void init_attract(AttractTask *task, void *arg);

#endif
