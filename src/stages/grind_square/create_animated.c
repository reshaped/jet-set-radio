#include "timing.h"
#include "stages/models.h"
#include "stages/placements.h"
#include "stages/grind_square/animated.h"

Task *create_stage6_animated(Task *parent, TaskPlacement *placement)
{
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id < 0) {
        return 0;
    }
    return create_task_with_arg(parent, (TaskCallback)update_stage6_animated,
                                (TaskCallback)draw_stage6_animated,
                                (TaskInit)init_stage6_animated,
                                (TaskCallback)destroy_stage6_animated,
                                sizeof(Stage6Animated), id, placement, 0);
}

void init_stage6_animated(Stage6Animated *prop, TaskPlacement *placement)
{
    int index;
    prop->state = PLATFORM_INIT;
    prop->timer = 0;
    index = placement->index;
    prop->placement = placement;
    prop->model = stage_object_models[index];
    prop->lod_model = stage_object_lod_models[index];
    prop->textures = stage_object_textures[index];
    prop->lod_textures = stage_object_lod_textures[index];
    prop->motion = placement->data.motion;
    prop->frame = -MOTION_STEP + prop->motion->frames;
    prop->scroll = &stage6_prop_scroll;
    prop->sounds[0] = 0;
    prop->sounds[1] = 0;
    prop->sounds[2] = 0;
    prop->sounds[3] = 0;
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->scale.x = placement->scale.x;
    prop->scale.y = placement->scale.y;
    prop->scale.z = placement->scale.z;
    prop->collision = create_collision_group(
        (CollisionModel *)(STAGE_BUFFER_ADDRESS + STAGE6_OFFSET(0x16a594)));
    prop->body = create_body(16, 1, 0, stage_object_collision[index]);
}
