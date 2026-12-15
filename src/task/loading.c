#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "timing.h"
#include "task/transition.h"
#include "camera/view.h"
#include "motion/motion.h"

typedef struct {
    Task task;
    float frame, loop_frame;
} Loading;

#if defined(JGR_EU) || defined(JGR_JP)
/* the Japanese and European releases load LOAD's member 0 at
 * LOADING_BUFFER. these four are its first words */
extern Model *loading_model, *loading_loop_model;
extern Motion *loading_motion, *loading_loop_motion;
#else
/* the US release points them at fixed addresses inside LOADING_BUFFER */
Model *loading_model = (Model *)0x8cf76cf8;
Motion *loading_motion = (Motion *)0x8cf7ac04;
Model *loading_loop_model = (Model *)0x8cf7bfa4;
Motion *loading_loop_motion = (Motion *)0x8cf7f2e0;
#endif

/* 85 degrees, in 1/65536 turns */
enum { LOADING_FOV = 0x3c71 };
/* the loading figure stands at z LOADING_Z in the camera's space.
 * draw_motion_offset shifts its image by LOADING_SHIFT_Y along the screen's
 * y */
enum { LOADING_Z = -80, LOADING_SHIFT_Y = 32 };

void loading_init(Loading *task);
void loading_update(Loading *task);
void loading_draw(Loading *task);
void loading_destroy(Loading *task);

void show_loading_screen(void)
{
    Task *loading = find_task(TASK_LOADING);
    Task *scene = find_task(TASK_SCENE);
    if (!loading) {
        create_task(scene, (TaskCallback)loading_update,
                    (TaskCallback)loading_draw, (TaskCallback)loading_init,
                    (TaskCallback)loading_destroy, sizeof(Loading),
                    TASK_LOADING, 0);
    }
}

void hide_loading_screen(void)
{
    Task *loading = find_task(TASK_LOADING);
    if (loading) {
        delete_task(loading);
    }
}

void loading_init(Loading *task)
{
    task->frame = task->loop_frame = 0;
    njSetBackColor(LOADING_GREEN, LOADING_GREEN, LOADING_GREEN);
}

void loading_update(Loading *task)
{
    task->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->task.matrix));
    advance_motion(loading_motion, &task->frame, MOTION_STEP, MOTION_LOOP);
    if (advance_motion(loading_loop_motion, &task->loop_frame, MOTION_STEP,
                       MOTION_CLAMP)) {
        task->loop_frame = 0;
    }
}

void loading_draw(Loading *task)
{
    Camera camera;
    njInitCamera(&camera);
    njSetCameraAngle(&camera, LOADING_FOV);
    njSetCamera(&camera);
    njCnkSetSimpleLight(1, 1, 1);
    njCnkSetSimpleLightColor(1, 1, 1);
    njCnkSetSimpleLightIntensity(1, 0.5F);
    njPushMatrixEx();
    translate(0, 0, LOADING_Z);
    njControl3D(0);
    draw_motion_offset(loading_model, loading_motion, task->frame, 0,
                       LOADING_SHIFT_Y, 0);
    draw_motion_offset(loading_loop_model, loading_loop_motion,
                       task->loop_frame, 0, LOADING_SHIFT_Y, 0);
    njPopMatrixEx();
}

void loading_destroy(Loading *task)
{
    if (!find_task(TASK_STAGE)) {
        njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
    }
}
