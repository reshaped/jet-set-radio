#include "stages/benten/breakable.h"

#define PROP(task) ((Stage3Breakable *)(task))

void draw_stage3_breakable(Task *task)
{
    if (in_view_a(&PROP(task)->position)) {
        njControl3D(0);
        if ((PROP(task)->flags & PROP_GROUP5) && PROP(task)->uv) {
            update_uv_animation(PROP(task)->model, PROP(task)->uv);
        }
        njSetTexture(PROP(task)->textures);
        if (PROP(task)->flags & PROP_STATIC) {
            njCnkEasyDrawObject(PROP(task)->model);
        } else {
            draw_motion(PROP(task)->model, PROP(task)->motion,
                        PROP(task)->frame, MESH_EASY);
        }
    }
}

void destroy_stage3_breakable(Task *task)
{
    free_body(PROP(task)->body);
    release_task_id(task->id);
    PROP(task)->placement->task = 0;
}
