#include "stages/benten/breakable.h"

Task *create_stage3_breakable(Task *parent, Stage3Placement *p, int flags)
{
    Stage3Breakable *prop;
    int index;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif

    prop = (Stage3Breakable *)create_task(
        parent, update_stage3_breakable, draw_stage3_breakable,
        init_stage3_breakable, destroy_stage3_breakable,
        sizeof(Stage3Breakable), id, 0);
    prop->flags = flags;
    prop->placement = p;
    prop->position = p->position;
    prop->rotation.x = p->rotation.x;
    prop->rotation.y = p->rotation.y;
    prop->rotation.z = p->rotation.z;
    prop->scale.x = p->scale.x;
    prop->scale.y = p->scale.y;
    prop->scale.z = p->scale.z;
    index = p->index;
    if (flags & PROP_GROUP5) {
        if (flags & PROP_STATIC) {
            prop->model = stage3_group5_models[index];
            prop->textures = stage3_group5_textures[index];
            prop->motion = 0;
            prop->uv = stage3_group5_uv[index];
            prop->body = create_body(16, 1, 0, stage3_group5_collision[index]);
        } else {
            prop->model = stage3_group5_models[index];
            prop->textures = stage3_group5_textures[index];
            prop->motion = p->data.motion;
            prop->uv = stage3_group5_uv[index];
            prop->body = create_body(16, 1, 0, stage3_group5_collision[index]);
        }
    } else if (flags & PROP_STATIC) {
        prop->model = stage3_group3_models[index];
        prop->textures = stage3_group3_textures[index];
        prop->motion = 0;
        prop->uv = 0;
        prop->body = create_body(16, 1, 0, stage3_group3_collision[index]);
    } else {
        prop->model = stage3_group3_models[index];
        prop->textures = stage3_group3_textures[index];
        prop->motion = p->data.motion;
        prop->uv = 0;
        prop->body = create_body(16, 1, 0, stage3_group3_collision[index]);
    }
    return &prop->task;
}

void init_stage3_breakable(Task *task)
{
    ((Stage3Breakable *)task)->state = BREAKABLE_INIT;
}
