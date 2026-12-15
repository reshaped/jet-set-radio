#ifndef JGR_TASK_TRAINING_H
#define JGR_TASK_TRAINING_H

#include "motion/motion.h"
#include "task/task.h"

enum {
    TRAINING_START,
    TRAINING_SHOW,
    TRAINING_READ,
    TRAINING_ACTIVE,
    TRAINING_WAIT,
    TRAINING_END
};

/* a stage's list holds lessons 0 to TRAINING_LAST_LESSON, then the closing
 * line */
#define TRAINING_LAST_LESSON 22
#define TRAINING_CLOSING_LINE 23

typedef struct {
    /* 1 until done or skipped, then 0. -1 marks the closing line */
    int enabled;
    const char *text;
} TrainingObjective;

typedef struct {
    Task task;
    int state;
    /* the stage's list for this language */
    TrainingObjective *objectives;
    int index, completed;
    unsigned ticks;
    /* the panel for the next objective shown. panels follow the order shown,
     * so a skipped lesson takes none */
    int next_message_slot;
} Training;

/* stage events start and stop the lessons. ensure_training_task does nothing
 * while a training task exists, or without TASK_HUD_ROOT */
void ensure_training_task(void);
void delete_training_task(void);
void update_training(Task *task);
/* the active objective's index, or -1 when none is active. an objective is
 * active from 3 seconds after its text appears until it is completed */
int current_training_objective(void);
/* set the training task's completed flag, which completes the active
 * objective on the task's next tick in TRAINING_ACTIVE. a call between
 * objectives completes the next one as soon as it turns active */
void complete_training_objective(void);
/* show the tutorial panel numbered message, replacing any panel on screen.
 * the panel enters over the length of the backing plate's motion, then stays
 * 2 seconds. the panel's own motion must be as long. a lesson's panel also
 * moves the backing plate by the panel's motion. nothing shows without
 * TASK_STAGE_RUN */
void show_training_message(int message);

/* the stage's objective lists, indexed by language, or 0 for a stage without
 * lessons. the training task writes their enabled flags */
TrainingObjective **stage_objectives_by_language(void);

/* the tutorial archive's panels. 0 to TRAINING_LAST_LESSON go to the
 * lessons in the order they show. TRAINING_BACKING_PLATE is the lesson
 * panels' backing plate, and 24 shows when a lesson is completed */
#define TRAINING_BACKING_PLATE 23
extern Model **tutorial_model_slots[25];
extern Motion **tutorial_motion_slots[25];

#endif
