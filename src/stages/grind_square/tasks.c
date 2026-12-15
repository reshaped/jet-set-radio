#include "stages/lod_prop.h"
#include "stages/place56.h"
#include "stages/grind_square/uv.h"
#include "stages/scaled_bounce.h"
#include "stages/grind_square/animated.h"

int stage6_object_state;

#pragma opt_common_subs off
void spawn_stage6_group3(Task *task, int cell)
{
    TaskPlacement *p;
    Task *parent = find_task(TASK_STAGE_EFFECTS);
    int id, task_id;

    if (parent) {
        stage_object_models = stage6_group3_models;
        stage_object_lod_models = stage6_group3_lod_models;
        stage_object_textures = stage6_group3_textures;
        stage_object_lod_textures = stage6_group3_lod_textures;
        stage_object_collision = stage6_group3_collision;
        p = stage6_group3_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                id = p->index;
                if (!PLACEMENT_INDEX(id, stage6_group3_models)) {
                    ++p;
                    continue;
                }
                if (!p->task) {
                    switch (id) {
                    case GRIND_SQUARE_PLATFORM:
                        p->task = create_stage6_animated(parent, p);
                        break;
                    case GRIND_SQUARE_SIMPLE_UV:
                        p->task =
                            create_stage6_uv_prop(parent, p, SCENERY_SIMPLE);
                        break;
                    case 0:
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                    case 6:
                    case 7:
                    case 8:
                    case 9:
                        p->task = create_stage6_uv_prop(
                            parent, p, SCENERY_EASY | SCENERY_ALWAYS_DRAW);
                        break;
                    case 12:
                    case 13:
                    case 17:
                    case GRIND_SQUARE_UV_WITH_MOTION_FLAG:
                    case 32:
                    case 34:
                        p->task =
                            create_stage6_uv_prop(parent, p, SCENERY_EASY);
                        break;
                    case 14:
                    case 15:
                    case 16:
                    case 18:
                    case 20:
                    case 21:
                    case 22:
                    case 23:
                    case 24:
                    case 26:
                    case 27:
                    case 28:
                    case 29:
                    case 30:
                    case 31:
                    case 33:
                        p->task =
                            create_flagged_lod_prop(parent, p, SCENERY_EASY);
                        break;
                    case 11:
                        break;
                    default:
                        task_id = reserve_task_id(TASK_CONTACT_PROP_FIRST,
                                                  TASK_CONTACT_PROP_LAST);
                        if (task_id >= 0) {
                            p->task = create_task_with_arg(
                                parent, (TaskCallback)step_scaled_bounce,
                                (TaskCallback)draw_scaled_bounce,
                                (TaskInit)init_scaled_bounce,
                                (TaskCallback)destroy_scaled_bounce,
                                sizeof(ScaledBounce), task_id, p, 0);
                        }
                        break;
                    }
                }
                ++p;
            }
        }
    }
}

#pragma opt_common_subs on
/* each task this deletes runs its destructor once the running update
 * returns. the destructor clears its placement's task, so respawn the cell's
 * placements only after that */
void delete_stage6_group3(Task *task, int cell)
{
    TaskPlacement *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        p = stage6_group3_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if (p->task) {
                    delete_task(p->task);
                    p->task = 0;
                }
                ++p;
            }
        }
    }
}

void clear_stage6_group3(Task *task, int cell)
{
    TaskPlacement *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        p = stage6_group3_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if (p->task) {
                    p->task = 0;
                }
                ++p;
            }
        }
    }
}

void init_stage6_object_state(void)
{
    stage6_object_state = 0;
}

void clear_stage6_object_state(void)
{
    stage6_object_state = 0;
}

SoundEffect *play_stage6_effect(Task *parent, unsigned sound, Vec3 *position)
{
    unsigned bank = (sound & 0xffff0000) >> 16;
    unsigned id = sound & 0xffff;
    return play_effect(EFFECT_POSITIONAL, parent, position, bank, id, -1);
}

void position_stage6_effect(SoundEffect *effect, Vec3 *position)
{
    position_effect(effect, position);
}
