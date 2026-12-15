#ifndef JGR_SCENE_H
#define JGR_SCENE_H

#include "task/task.h"

enum SceneId {
    SCENE_NONE = -1,
    SCENE_TITLE_LOAD = 0,
    SCENE_OPENING_LOGO = 1,
    SCENE_OPENING = 2,
    SCENE_TITLE = 3,
    SCENE_LOGO_PAGES = 4,
    SCENE_GARAGE = 5,
    SCENE_EDITOR = 6,
    SCENE_DEMO = 7,
    SCENE_STAGE = 8,
    SCENE_LOGO = 9,
    SCENE_LOAD = 11,
    SCENE_SAVE = 12,
    SCENE_ENDING = 14,
    SCENE_SAVE_PROMPT = 15
};
/* the largest ID request_scene takes. no scene has ID 10, 13 or 16 */
enum { SCENE_ID_MAX = 16 };

typedef struct Scene Scene;
typedef void (*SceneStep)(Scene *);

/* the skater and the mission the scene runs. the stage run's task and the
 * attract run's take a pointer to it as their init's argument. each keeps the
 * pointer.
 * sequence is the title cycle's district, a StageGroup. the cycle runs
 * STAGE_SHIBUYA, STAGE_KOGANE, STAGE_BENTEN and STAGE_BANTAM in turn */
typedef struct {
    int character;
    unsigned stage_group;
    int stage_index; /* the mission's index in its row of stage_groups */
    int replay_status, reserved;
    unsigned sequence;
} SceneSelection;

struct Scene {
    Task task;
    int reserved[2];
    unsigned next_task;
    SceneSelection selection;
    int reserved_after_selection;
    int selected_skater;
    int reserved_after_skater[2];
    int scene_flag;
    /* the script scene_load_stage chose, a local of that step. it is stale
     * once the step returns */
    struct TransitionStep *script;
    SceneStep step;
    int requested, current, previous;
};

typedef struct {
    Task task;
    int state;
    /* ticks without input, for the idle dimmer. after a reset, ticks of the
     * wait before the title reloads */
    int timer;
    int reset_requested;
    /* the title cycle's district, kept while a reset rebuilds the scene task */
    int sequence;
} MainTask;

/* the scene task holds three slots of scene IDs: requested, current and
 * previous. the four calls that change the task return 1, or 0 without a
 * scene task */

/* set the three slots to SCENE_NONE */
int clear_scene_slots(void);
/* move current to previous, make id current and empty requested. a step
 * calls this as its scene begins */
int enter_scene(int id);
/* record id in requested, for the running step to act on. an ID below 0 or
 * over SCENE_ID_MAX returns 0 and records nothing */
int request_scene(int id);
/* these return their slot, or 0, SCENE_TITLE_LOAD, without a scene task */
int requested_scene(void);
int previous_scene(void);
/* set the scene task's next_task */
int set_next_task(int next_task);

/* whether pad 0 has input this tick: a button, the stick or a trigger */
int input_active(void);
int idle_allowed(void);
/* start the idle dimmer under parent, or return the one already running */
Task *start_idle(Task *parent);
/* when reset_exits_game (reset.c) returns 1, exit to the boot ROM. otherwise
 * delete the scene task, release every texture and move the title cycle on
 * to its next district. the main task then restarts the title */
void reset_game(MainTask *main);

/* the scene task's callbacks. each update runs scene->step once. a step
 * moves the scene on by setting step */
void scene_init(Scene *);
void scene_update(Scene *);
/* ask the main task to reset the game, as the reset buttons do. the main
 * task updates even while the queue is paused, busy or disabled. it resets
 * once can_leave_card_menu allows it */
void request_reset(void);
void main_task_init(MainTask *);
void main_task_update(MainTask *);
void main_task_destroy(MainTask *);
void main_task_draw(MainTask *);

/* the opening, the title and the attract run. reset_exit_steps (reset.c)
 * and no_idle_steps (idle.c) list each of these steps by address, down to
 * scene_leave_attract */
void scene_enter_opening_logo(Scene *);
void scene_start_opening_logo(Scene *);
void scene_wait_opening_logo(Scene *);
void scene_finish_opening_logo(Scene *);
void scene_load_opening(Scene *);
void scene_start_opening(Scene *);
void scene_wait_opening(Scene *);
void scene_finish_opening(Scene *);
void scene_load_title(Scene *);
void scene_start_logo(Scene *);
void scene_wait_logo(Scene *);
void scene_load_replay(Scene *);
void scene_enter_title(Scene *);
void scene_wait_title_assets(Scene *);
void scene_begin_attract(Scene *);
void scene_leave_title(Scene *);

void scene_choose_attract_skater(Scene *);
void scene_load_attract_mission(Scene *);
void scene_load_attract_set(Scene *);
void scene_load_attract_area(Scene *);
void scene_load_attract_skater(Scene *);
void scene_wait_attract_skater(Scene *);
void scene_start_attract(Scene *);
void scene_wait_attract(Scene *);
void scene_leave_attract(Scene *);

/* the garage and the graffiti editor. scene_leave_garage turns to the
 * editor when next_task is TASK_EDITOR. the editor's steps end at
 * scene_load_garage */
void scene_load_garage(Scene *);
void scene_start_garage(Scene *);
void scene_wait_garage(Scene *);
void scene_leave_garage(Scene *);
void scene_start_editor(Scene *);

void scene_load_mission(Scene *);
void scene_load_mission_set(Scene *);
void scene_load_stage(Scene *);
void scene_load_skater(Scene *);
void scene_load_promo(Scene *);
void scene_start_stage(Scene *);

/* a demo, after which the scene goes where request_scene last asked */
void scene_load_demo(Scene *);
void scene_start_demo(Scene *);
void scene_wait_demo(Scene *);
void scene_finish_demo(Scene *);

/* the save dialog, to load or to save. a load goes on to the scene
 * requested, and a save back to the scene before it */
void scene_prepare_load(Scene *);
void scene_start_load(Scene *);
void scene_prepare_save(Scene *);
void scene_start_save(Scene *);

void scene_start_ending(Scene *);
void scene_wait_ending(Scene *);
void scene_leave_ending(Scene *);
void scene_load_save_prompt(Scene *);

/* the GarageScreen the garage menu recorded as it last left. a new garage
 * menu takes it over, and reset_game sets GARAGE_STAGE_MAP */
extern int garage_screen;
/* the GraffitiReader task while one runs (graffiti/graffiti_reader.h), else
 * null */
extern Task *graffiti_reader;

#endif
