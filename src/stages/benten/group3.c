#include "stages/benten/script_prop.h"

Stage3ScriptProp *stage3_script_prop;

Task *create_stage3_script_prop(Task *parent, Stage3Placement *arg)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    stage3_script_prop = (Stage3ScriptProp *)create_task_with_arg(
        parent, (TaskCallback)update_stage3_script_prop,
        (TaskCallback)draw_stage3_script_prop,
        (TaskInit)init_stage3_script_prop,
        (TaskCallback)destroy_stage3_script_prop, sizeof(Stage3ScriptProp), id,
        arg, 0);
    return (Task *)stage3_script_prop;
}
