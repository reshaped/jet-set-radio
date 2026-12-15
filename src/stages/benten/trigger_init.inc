#include "stages/benten/trigger.h"

void TRIGGER_UPDATE(TriggerProp *);
void TRIGGER_DRAW(TriggerProp *);
void TRIGGER_INIT(TriggerProp *, Stage3Placement *);
void TRIGGER_DESTROY(TriggerProp *);

Task *TRIGGER_CREATE(Task *parent, Stage3Placement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    /* @bug with no shared ID free, the original creates the task under
     * ID -1 */
#ifdef NONMATCHING
    if (id < 0) {
        return 0;
    }
#endif
    return create_task_with_arg(
        parent, (TaskCallback)TRIGGER_UPDATE, (TaskCallback)TRIGGER_DRAW,
        (TaskInit)TRIGGER_INIT, (TaskCallback)TRIGGER_DESTROY,
        sizeof(TriggerProp), id, placement, 0);
}

void TRIGGER_INIT(TriggerProp *prop, Stage3Placement *placement)
{
    int index;
    prop->state = TRIGGER_START;
    prop->flags = 0;
    index = placement->index;
    prop->placement = placement;
    prop->model = stage3_group3_models[index];
    prop->textures = stage3_group3_textures[index];
    prop->motion = placement->data.motion;
    prop->frame = 0;
    prop->timer = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->body = create_body(16, 1, 0, stage3_group3_collision[index]);
    prop->sound = object_sound(index);
}
