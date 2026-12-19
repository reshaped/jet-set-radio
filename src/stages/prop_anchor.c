#include "timing.h"
#include "stages/reactive_prop.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include <props.h>
#endif

/* each tick, a swaying prop's speed becomes this share of the turn back to
 * its placement's rotation */
#define SPRING 0.2F

static inline void place_anchor(PropAnchor *anchor)
{
    njPushMatrixEx();
    translate(anchor->position.x, anchor->position.y, anchor->position.z);
    njRotateXYZ(0, anchor->rotation.x, anchor->rotation.y, anchor->rotation.z);
}

Task *create_reactive_prop(
    Task *parent, Model *model, Model *alt_model, TextureList *textures,
    Model *model_b, Model *alt_b, TextureList *textures_b, Motion *track_b,
    Model *model_c, Model *alt_c, TextureList *textures_c, Motion *track_c,
    CollisionModel *collision, CollisionModel *alt_collision,
    int reacts_to_motion_tag, int priority, int reacts_to_delayed_release_tag,
    int sway_enabled, StageObjectPlacement *p)
{
    PropAnchor *anchor = 0;
    ReactiveProp *prop;
    int id;

    if (model) {
        int first = TASK_SHARED_FIRST, last = TASK_SHARED_LAST;
        id = reserve_task_id(first, last);
        if (id >= 0) {
            anchor = (PropAnchor *)create_task_with_arg(
                parent, (TaskCallback)update_prop_anchor,
                (TaskCallback)draw_prop_anchor, (TaskInit)init_prop_anchor,
                (TaskCallback)destroy_prop_anchor, sizeof(PropAnchor), id, 0,
                TASK_WHEN_BUSY);
            if (anchor) {
                anchor->model = model;
                anchor->textures = textures;
                anchor->position = p->position;
                anchor->rotation.x = p->rotation.x;
                anchor->rotation.y = p->rotation.y;
                anchor->rotation.z = p->rotation.z;
                anchor->collision = 0;
            }
        }
        if (anchor) {
            if (priority) {
                id = reserve_task_id(TASK_PRIORITY_PROP_FIRST,
                                     TASK_PRIORITY_PROP_LAST);
            } else {
                id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            }
            if (id >= 0) {
                prop = (ReactiveProp *)create_task_with_arg(
                    &anchor->task, (TaskCallback)update_reactive_prop,
                    (TaskCallback)draw_reactive_prop,
                    (TaskInit)init_reactive_prop,
                    (TaskCallback)destroy_reactive_prop, sizeof(ReactiveProp),
                    id, 0, TASK_WHEN_BUSY);
                if (prop) {
                    prop->model = model;
                    prop->near_model = model;
                    prop->far_model = alt_model;
                    prop->textures = textures;
                    if (collision) {
                        prop->main_collision =
                            create_collision_group(collision);
                    } else {
                        prop->main_collision = 0;
                    }
                    if (alt_collision) {
                        prop->alt_collision =
                            create_collision_group(alt_collision);
                    } else {
                        prop->alt_collision = 0;
                    }
                    prop->collision = prop->main_collision;
                    prop->model_a = model;
                    prop->alt_a = alt_model;
                    prop->textures_a = textures;
                    prop->model_b = model_b;
                    prop->alt_b = alt_b;
                    prop->textures_b = textures_b;
                    prop->track_b = track_b;
                    prop->model_c = model_c;
                    prop->alt_c = alt_c;
                    prop->textures_c = textures_c;
                    prop->track_c = track_c;
                    prop->position = p->position;
                    prop->rotation.x = p->rotation.x;
                    prop->rotation.y = p->rotation.y;
                    prop->rotation.z = p->rotation.z;
                    prop->placement = p;
                    prop->reacts_to_motion_tag = reacts_to_motion_tag;
                    prop->reacts_to_delayed_release_tag =
                        reacts_to_delayed_release_tag;
                    prop->priority = priority;
                    prop->sway_enabled = sway_enabled;
                }
                anchor->prop = prop;
            }
        }
    } else if (collision) {
        id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
        if (id >= 0) {
            anchor = (PropAnchor *)create_task_with_arg(
                parent, (TaskCallback)update_collision_anchor, 0,
                (TaskInit)init_prop_anchor, (TaskCallback)destroy_prop_anchor,
                sizeof(PropAnchor), id, 0, TASK_WHEN_BUSY);
            if (anchor) {
                anchor->model = 0;
                anchor->textures = 0;
                anchor->position = p->position;
                anchor->rotation.x = p->rotation.x;
                anchor->rotation.y = p->rotation.y;
                anchor->rotation.z = p->rotation.z;
                place_anchor(anchor);
                anchor->collision = create_collision_group(collision);
                njPopMatrixEx();
            }
        }
    }
    return (Task *)anchor;
}

void init_prop_anchor(PropAnchor *anchor, void *arg)
{
    anchor->state = 0;
}

void destroy_prop_anchor(PropAnchor *anchor)
{
    if (anchor->collision) {
        free_collision_group(anchor->collision);
    }
    release_task_id(anchor->task.id);
}

/* @bug an anchor whose child ReactiveProp couldn't be made keeps a null
 * prop, which this reads through */
void update_prop_anchor(PropAnchor *anchor)
{
    switch (anchor->prop->state) {
    case REACTIVE_IDLE:
    case REACTIVE_FINISH_MOTION:
    case REACTIVE_RELEASE:
    case REACTIVE_RESET:
    case REACTIVE_START_DELAY:
    case REACTIVE_WAIT:
        anchor->task.draw = (TaskCallback)draw_prop_anchor;
        prepare_prop_anchor(anchor);
        break;
    default:
        anchor->task.draw = 0;
        break;
    }
}

void update_collision_anchor(PropAnchor *anchor)
{
    stage_reference_distance_sq(&anchor->position);
    place_anchor(anchor);
    if (anchor->collision && !queue_busy) {
        register_group(anchor->collision, &anchor->hits, anchor->task.id);
    }
    anchor->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(anchor->task.matrix));
    njPopMatrixEx();
}

void draw_prop_anchor(PropAnchor *anchor)
{
    if (stage_in_range(anchor->position.x, anchor->position.z) &&
        in_view_b(&anchor->position)) {
        apply_cell_lighting();
        njSetTexture(anchor->textures);
        njControl3D(0x4400);
#if defined(DREAMCAST) && SHINE_SCENERY
        draw_prop_base(anchor->model);
#else
        njCnkEasyDrawObject(anchor->model->child->sibling);
        njControl3D(0);
        njCnkEasyDrawModel(anchor->model->mesh);
#endif
    }
}

void prepare_prop_anchor(PropAnchor *anchor)
{
    float distance = stage_reference_distance_sq(&anchor->position);
    anchor->model = anchor->prop->model;
    anchor->textures = anchor->prop->textures;
    place_anchor(anchor);
    anchor->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(anchor->task.matrix));
    njPopMatrixEx();
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&anchor->task, (CommandCallback)draw_anchor_command,
                       (CommandInit)init_anchor_command,
                       (CommandCallback)destroy_anchor_command,
                       sizeof(AnchorCommand));
    }
}

void init_anchor_command(PropAnchor *anchor, AnchorCommand *cmd)
{
    cmd->anchor = anchor;
}

void destroy_anchor_command(AnchorCommand *cmd)
{
}

void draw_anchor_command(AnchorCommand *cmd)
{
    draw_prop_anchor(cmd->anchor);
}

void init_reactive_prop(ReactiveProp *prop, void *arg)
{
    prop->state = REACTIVE_IDLE;
    prop->frame = 0.0F;
    prop->speed = MOTION_STEP;
    prop->sound = 0;
    prop->spring = SPRING;
    prop->settled = 1;
}

void destroy_reactive_prop(ReactiveProp *prop)
{
    if (prop->main_collision) {
        free_collision_group(prop->main_collision);
    }
    if (prop->alt_collision) {
        free_collision_group(prop->alt_collision);
    }
    release_task_id(prop->task.id);
}
