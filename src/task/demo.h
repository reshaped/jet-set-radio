#ifndef JGR_DEMO_H
#define JGR_DEMO_H

/* a demo's flags. DEMO_CAN_SKIP lets START end the demo. after a DEMO_SAVE
 * demo the scene offers to save */
enum { DEMO_COUNT = 35, DEMO_CAN_SKIP = 1, DEMO_SAVE = 2 };

typedef struct {
    int id;
    int group;
    unsigned mask;
    int variant;
    char name[52];
    int next; /* the demo that plays after this one, or -1 */
    unsigned flags;
} Demo;

/* set when START skips a demo. the skipped demo's next doesn't play, and the
 * scene offers to save in its place */
extern int demo_skipped;
/* the story demo for the current mission and the save's progress, or -1 for
 * none. PROGRESS_SHIBUYA_4, PROGRESS_KOGANE_4 and PROGRESS_BENTEN_4 share
 * three demos. for one of those missions it never returns unless the save
 * has progress in at least one of them */
int choose_demo(void);
/* queue the demo to play and request the scene that follows it. after the
 * title the demo is 29, the catalogue's DEMO_30, and the scene SCENE_STAGE.
 * after any other scene the demo is choose_demo's and the scene
 * SCENE_GARAGE. it returns 1, or 0 when choose_demo has none. neither
 * argument is used */
int prepare_demo(int group, int mask);
/* nonzero while a demo sequence task exists */
int demo_playing(void);
/* create the demo stage loader under the scene, unless it exists */
void ensure_demo_stage_loader(void);
/* copy the demo's catalogue entry to dest and return 1. an ID with no entry
 * returns 0 and leaves dest as it was */
int lookup_demo(int id, Demo *dest);
/* queued_demo is the demo that play_next_demo last queued, or -1 once its
 * sequence has ended. ended_demo is the demo whose sequence ended last,
 * or -1 before any has */
int queued_demo(void);
int ended_demo(void);
void set_queued_demo(int id);
void set_ended_demo(int id);

/* ticks since the replay task began. draw_view_command samples the replay
 * camera at this time */
extern float replay_elapsed;

#endif
