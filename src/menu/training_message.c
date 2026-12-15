#include "timing.h"
#include "menu/training.h"
#include "menu/menu_render.h"
#include "task/draw.h"
#include "motion/motion.h"

enum { MESSAGE_START, MESSAGE_ENTER, MESSAGE_HOLD, MESSAGE_DONE };

typedef struct {
    Task task;
    short state, message;
    int remaining;
    float frame;
} TrainingMessage;

void init_training_message(Task *);
void destroy_training_message(Task *);
void update_training_message(Task *);
void draw_training_message(Task *);

#pragma opt_common_subs off
void show_training_message(int message)
{
    TrainingMessage *display =
        (TrainingMessage *)find_task(TASK_TRAINING_MESSAGE);

    if (!display) {
        Task *parent = find_task(TASK_STAGE_RUN);
        if (!parent) {
            return;
        }
        display = (TrainingMessage *)create_task(
            parent, update_training_message, draw_training_message,
            init_training_message, destroy_training_message,
            sizeof(TrainingMessage), TASK_TRAINING_MESSAGE, 0);
    }
    display->message = message;
    display->state = MESSAGE_START;
}

#pragma opt_common_subs reset
void init_training_message(Task *task)
{
    ((TrainingMessage *)task)->state = MESSAGE_START;
}

void destroy_training_message(Task *task)
{
}

#define DISPLAY(task) ((TrainingMessage *)(task))

void update_training_message(Task *task)
{

    switch (DISPLAY(task)->state) {
    case MESSAGE_START:
        DISPLAY(task)->remaining = 2 * GAME_TICKS_PER_SECOND;
        DISPLAY(task)->frame = 0;
        DISPLAY(task)->state = MESSAGE_ENTER;
        break;
    case MESSAGE_ENTER:
        if (advance_motion(*tutorial_motion_slots[TRAINING_BACKING_PLATE],
                           &DISPLAY(task)->frame, MOTION_STEP, MOTION_CLAMP)) {
            DISPLAY(task)->state = MESSAGE_HOLD;
        }
        break;
    case MESSAGE_HOLD:
        if (--DISPLAY(task)->remaining < 0) {
            DISPLAY(task)->state = MESSAGE_DONE;
            delete_task(task);
        }
        break;
    case MESSAGE_DONE:
        break;
    }
}

void draw_training_message(Task *task)
{
    View view;

    if (!queue_disabled) {
        njInitView(&view);
        view.position.y = 0.15F;
        njSetView(&view);
        njCnkSetEasyLight(1, 1, 1);
        njCnkSetEasyLightIntensity(1, 1);
        njCnkSetEasyLightColor(1, 1, 1);
        njControl3D(0);
        njPushMatrixEx();
        njTranslate(0, 0, 0, -1.3F);
        njScale(0, 0.03F, 0.03F, 0.03F);
        draw_motion(*tutorial_model_slots[DISPLAY(task)->message],
                    *tutorial_motion_slots[DISPLAY(task)->message],
                    DISPLAY(task)->frame, MESH_EASY);
        if (DISPLAY(task)->message < TRAINING_BACKING_PLATE) {
            draw_motion(*tutorial_model_slots[TRAINING_BACKING_PLATE],
                        *tutorial_motion_slots[DISPLAY(task)->message],
                        DISPLAY(task)->frame, MESH_EASY);
        }
        njPopMatrixEx();
        request_camera_restore();
    }
}
