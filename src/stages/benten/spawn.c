#include "stages/stage_parents.h"
#include "stages/benten/district.h"
#include "stages/animated_prop.h"
#include "stages/blinking_prop.h"
#include "stages/flying_prop.h"
#include "stages/scaled_bounce.h"
#include "stages/placements.h"
#include "sound/ambient_sound.h"
#include "stages/object_models.h"

void spawn_stage3_group3(Task *task, int cell)
{
    Stage3Placement **list;
    int index;
    Task *parent;
    Stage3Placement *p;
    int id;

    parent = find_task(TASK_STAGE_EFFECTS);
    if (parent) {
        stage_object_models = stage3_group3_models;
        stage_object_textures = stage3_group3_textures;
        stage_object_collision = stage3_group3_collision;
        stage_object_alt_models = stage3_group3_alt_models;
        list = stage3_group3_cells[cell];
        if (list) {
            while ((p = *list)) {
                index = p->index;
                if (index < 0) {
                    ++list;
                    continue;
                }
                if (!p->task) {
                    switch (index) {
                    case BENTEN_FLYING_A:
                    case BENTEN_FLYING_B:
                    case BENTEN_FLYING_C:
                    case BENTEN_FLYING_D:
                    case BENTEN_FLYING_E:
                    case BENTEN_FLYING_F:
                    case BENTEN_FLYING_G:
                    case BENTEN_FLYING_H:
                        id = reserve_task_id(TASK_SHARED_FIRST,
                                             TASK_SHARED_LAST);
                        if (id >= 0) {
                            p->task = create_flying_prop(parent, id, p);
                            task = p->task;
                            if (task) {
                                ((FlyingProp *)task)->sound_id =
                                    object_sound(index);
                            }
                        }
                        break;
                    case BENTEN_BLINK_A:
                    case BENTEN_BLINK_B:
                        p->task = create_blinking_prop(parent, p);
                        task = p->task;
                        if (task) {
                            BlinkingProp *prop = (BlinkingProp *)task;
                            if (prop) {
                                prop->sound_id = object_sound(index);
                            }
                        }
                        break;
                    case BENTEN_ANIMATED_A:
                    case BENTEN_ANIMATED_B:
                    case BENTEN_ANIMATED_C:
                    case BENTEN_ANIMATED_D:
                    case BENTEN_ANIMATED_E:
                    case BENTEN_ANIMATED_F:
                    case BENTEN_ANIMATED_G:
                    case BENTEN_ANIMATED_H:
                        id = reserve_task_id(TASK_SHARED_FIRST,
                                             TASK_SHARED_LAST);
                        if (id >= 0) {
                            p->task = create_task_with_arg(
                                parent, (TaskCallback)update_animated_prop,
                                (TaskCallback)draw_animated_prop,
                                (TaskInit)init_scaled_prop,
                                (TaskCallback)destroy_scaled_prop,
                                sizeof(AnimatedProp), id, p, 0);
                            task = p->task;
                            if (task) {
                                AnimatedProp *prop = (AnimatedProp *)task;
                                prop->sound_id = object_sound(index);
                                prop->sound_bank = object_sound_bank(index);
                            }
                        }
                        break;
                    case BENTEN_SWING:
                        p->task = create_stage3_swing(parent, p);
                        break;
                    case BENTEN_LOOP:
                        p->task = create_stage3_loop_prop(parent, p);
                        break;
                    case BENTEN_PROXIMITY:
                        p->task = create_proximity_prop(parent, p);
                        break;
                    case BENTEN_BODY_LOOP:
                        p->task = create_stage3_body_loop(parent, p);
                        break;
                    case BENTEN_BILLBOARD_A:
                    case BENTEN_BILLBOARD_B:
                    case BENTEN_BILLBOARD_C:
                        p->task = create_stage3_billboard(parent, p);
                        break;
                    case BENTEN_SCRIPTED:
                    case BENTEN_CONTACT_A:
                    case BENTEN_CONTACT_B:
                        /* spawn_persistent_stage3_props makes these props
                         * once, when the stage starts */
                        break;
                    default:
                        id = reserve_task_id(TASK_CONTACT_PROP_FIRST,
                                             TASK_CONTACT_PROP_LAST);
                        if (id >= 0) {
                            p->task = create_task_with_arg(
                                parent, (TaskCallback)step_scaled_bounce,
                                (TaskCallback)draw_scaled_bounce,
                                (TaskInit)init_scaled_bounce,
                                (TaskCallback)destroy_scaled_bounce,
                                sizeof(ScaledBounce), id, p, 0);
                            task = p->task;
                            if (task) {
                                ((ScaledBounce *)task)->sound_id =
                                    object_sound(index);
                            }
                        }
                        break;
                    }
                }
                ++list;
            }
        }
    }
}
