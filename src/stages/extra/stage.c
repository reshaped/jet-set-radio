#include "archives/buffers.h"
#include "stages/group.h"
#include "stages/draw.h"

/* start_extra_stage points extra_stage at STAGECHK.AFS member 0, loaded at
 * stage_buffer. the member opens with the one model the extra stage draws,
 * then the collision update_extra_stage registers */
typedef struct {
    Model *model;
    void *collision;
} ExtraStage;

ExtraStage *extra_stage;

int extra_cell_area(int cell)
{
    return 0;
}

void init_extra_stage(Task *task)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

void destroy_extra_stage(Task *task)
{
    njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
}

void start_extra_stage(Task *task)
{
    reset_stage_cells();
    init_stage_events(task, 0);
    extra_stage = (ExtraStage *)stage_buffer;
}

void finish_extra_stage(Task *task)
{
    delete_stage_triggers(task);
}

int update_extra_stage(Task *task)
{
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (extra_stage->collision) {
        register_special(extra_stage->collision, TASK_STAGE);
    }
    return STAGE_RUNNING;
}

void draw_extra_stage(Task *task)
{
    njControl3D(0);
    find_task(TASK_PLAYER);
    if (extra_stage->model) {
        njCnkEasyDrawObject(extra_stage->model);
    }
}

void draw_child_extra_stage(Command *cmd)
{
}
