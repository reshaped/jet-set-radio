#include "timing.h"
#include "stages/motion_prop.h"
#include "draw/matrix.h"
#include "stages/benten/district.h"
#include "stages/prop_callbacks.h"

void init_stage3_billboard(Task *task, void *arg)
{
    Stage3Billboard *prop = (Stage3Billboard *)task;
    Stage3Placement *p = arg;
    int index;

    prop->state = BILLBOARD_INIT;
    index = p->index;
    prop->placement = p;
    prop->model = stage3_group3_models[index];
    prop->textures = stage3_group3_textures[index];
    prop->motion = p->data.motion;
    prop->frame = 0;
    prop->position = p->position;
    prop->rotation.x = p->rotation.x;
    prop->rotation.y = p->rotation.y;
    prop->rotation.z = p->rotation.z;
    prop->scale.x = p->scale.x;
    prop->scale.y = p->scale.y;
    prop->scale.z = p->scale.z;
}

void update_stage3_billboard(Task *task)
{
    Stage3Billboard *prop = (Stage3Billboard *)task;

    switch (prop->state) {
    case BILLBOARD_INIT:
        prop->state = BILLBOARD_PLAY;
        break;
    case BILLBOARD_PLAY:
        prop->frame += MOTION_STEP;
        if (prop->frame >= prop->motion->frames + (-1.0F)) {
            prop->frame = 0;
        }
        break;
    case BILLBOARD_HOLD:
        break;
    case BILLBOARD_STOP:
        break;
    }
#ifdef NONMATCHING
    if (!reuse_prop_matrix(task, 1)) {
        njPushMatrixEx();
        njTranslateEx(&prop->position);
        njScaleEx(&prop->scale);
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();
    }
#else
    njPushMatrixEx();
    njTranslateEx(&prop->position);
    njScaleEx(&prop->scale);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
#endif
    if (stage_reference_distance_sq(&prop->position) < PROP_DRAW_DISTANCE_SQ) {
        queue_prop_draw(task, prop->textures, prop->model, 0, 0);
    }
#ifndef NONMATCHING
    njPopMatrixEx();
#endif
}

#define PROP(task) ((Stage3Billboard *)(task))

void draw_stage3_billboard(Task *task)
{
    if (in_view_a(&PROP(task)->position)) {
        njControl3D(0);
        njSetTexture(PROP(task)->textures);
        njPushMatrix(0);
        njUnitRotPortion(0);
        draw_motion(PROP(task)->model, PROP(task)->motion, PROP(task)->frame,
                    MESH_EASY);
        njPopMatrix(1);
    }
}

void destroy_stage3_billboard(Task *task)
{
    release_task_id(task->id);
    PROP(task)->placement->task = 0;
}
