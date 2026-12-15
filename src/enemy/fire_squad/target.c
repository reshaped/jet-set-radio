#include "enemy/fire_squad/fire_squad.h"
#include "stages/stage_targets.h"

#pragma opt_propagation off
#pragma opt_common_subs off
#define OWNER(m) ((m)->group->enemy)
#define TARGET(m) (OWNER(m)->group_target)

void draw_fire_squad_member_target(Task *task)
{
    EnemyTask *owner = OWNER(MEMBER(task));
    if (draw_target_effect(owner->group_target, &owner->target_frame)) {
        njSetTexture(OWNER(MEMBER(task))->target_textures);
        draw_motion(TARGET(MEMBER(task))->model, MEMBER(task)->motion, 0,
                    MESH_SIMPLE);
    }
}
