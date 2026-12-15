#ifndef JGR_STAGE_PLAY_H
#define JGR_STAGE_PLAY_H

#include "task/scene.h"

enum PlayStep {
    PLAY_START = 0,
    PLAY_WAIT_QUEUE = 1,
    PLAY_WAIT_BRIEFING = 2,
    PLAY_RUNNING = 3,
    PLAY_PAUSE = 4,
    PLAY_STAGE_CLEAR = 5,
    PLAY_WAIT_RESULTS = 6,
    PLAY_TIMED_CLEAR = 7,
    PLAY_TIME_UP = 8,
    PLAY_STAGE_FAILED = 9,
    PLAY_WAIT_RETRY = 10,
    PLAY_EXIT = 11,
    PLAY_WAIT_EXIT = 12,
    PLAY_SKIP = 13,
    PLAY_WAIT_SKIP = 14
};

typedef struct {
    Task task;
    int step;
    Task *menu;
    int reserved;
    SceneSelection *selection;
    /* ticks in PLAY_RUNNING or PLAY_PAUSE since the task last opened or
     * closed the pause menu. START acts only past half a second of them */
    unsigned ticks;
    int reserved_before_intro, has_intro;
} PlayTask;

/* whether each outcome is pending. each reads 0 while the pause menu is
 * open. nothing requests a target clear, so target_clear_requested always
 * reads 0 */
int stage_clear_requested(void);
int target_clear_requested(void);
int timed_clear_requested(void);
int time_up_requested(void);
int stage_failure_requested(void);

/* set or clear each outcome. clear_play_requests clears them all */
void set_stage_clear_request(int value);
void set_timed_clear_request(int value);
void set_time_up_request(int value);
void set_stage_failure_request(int value);
void clear_play_requests(void);
/* set the play task's step, if there is a play task */
void set_play_step(int step);
/* pause the game and replay its last QUEUE_COUNT ticks of draw queues,
 * oldest first, one a tick. replay_camera gets camera. the game resumes once
 * the replay ends */
void start_replay(Task *parent, int camera);

/* the play task's initializers, each taking a SceneSelection as arg.
 * init_demo_play starts attract playback with rand seeded to 0, and
 * init_play_task seeds rand from the timer. init_stage_preview leaves rand
 * as it is */
void init_play_task(Task *task, void *arg);
void init_demo_play(Task *task, void *arg);
void init_stage_preview(Task *task, void *arg);
void update_play_task(Task *task);
void destroy_play_task(Task *task);

#endif
