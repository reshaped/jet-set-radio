#include "timing.h"
#include "stages/view.h"
#include "effect/player_effect_assets.h"
#include "draw/ninja_state.h"
#include "event/attract.h"
#include "draw/matrix.h"
#include "stage_targets.h"
#include "task/draw.h"
#include "task/pool.h"
#include "stages/draw.h"
#ifdef NONMATCHING
#include "stages/motion_prop.h"
#endif
#if defined(DREAMCAST) && SHINE_SCENERY
#include <dc/render.h>
#endif

/* what init_target_command copies from the target as the command is
 * queued. draw_target_command reads only color and flashing */
typedef struct {
    Command command;
    StageTarget *target;
    float frame;
    TargetColor color;
    int flashing, completed;
} TargetCommand;

void init_target_command(StageTarget *, TargetCommand *);
void destroy_target_command(TargetCommand *);
void draw_target_command(TargetCommand *);

#define TARGET(task) ((StageTarget *)(task))

/* the indices in player_effect_models and player_effect_motions of the
 * marker on a target not yet painted, a required one or an optional one */
#define REQUIRED_MARKER 17
#define OPTIONAL_MARKER 2

/* a flashing target brightens from black by this each tick, and starts
 * over from black past white */
#define FLASH_STEP 0.1F

/* squared distances. update_stage_target queues its command within 130
 * units of the stage reference. draw_stage_target draws within 1200 of
 * the camera */
#define COMMAND_DISTANCE_SQ 16900.0F
#define DRAW_DISTANCE_SQ 1440000.0F

void destroy_stage_target(Task *task)
{
    if (TARGET(task)->transform) {
        syFree(TARGET(task)->transform);
    }
    free_if_nonnull(TARGET(task)->state);
    release_task_id(TARGET(task)->task.id);
}

#pragma opt_common_subs off
void update_stage_target(Task *task)
{
    float distance = stage_reference_distance_sq(&TARGET(task)->position);

#ifdef NONMATCHING
    if (!TARGET(task)->state) {
        return;
    }
#endif
    if (!queue_busy) {
        update_target_instance(TARGET(task)->state, &TARGET(task)->hit);
    }
    TARGET(task)->model = TARGET(task)->required
                              ? player_effect_models[REQUIRED_MARKER]
                              : player_effect_models[OPTIONAL_MARKER];
    TARGET(task)->motion = TARGET(task)->required
                               ? player_effect_motions[REQUIRED_MARKER]
                               : player_effect_motions[OPTIONAL_MARKER];

    if (!TARGET(task)->state->completed) {
        TARGET(task)->frame += MOTION_STEP;
        if (TARGET(task)->frame >= TARGET(task)->motion->frames) {
            TARGET(task)->frame -= TARGET(task)->motion->frames;
        }
    }
    if (TARGET(task)->state->flashing == 1) {
        TARGET(task)->color.red += FLASH_STEP;
        TARGET(task)->color.green += FLASH_STEP;
        TARGET(task)->color.blue += FLASH_STEP;
        if (TARGET(task)->color.red > 1.0F) {
            TARGET(task)->color.red = 0.0F;
            TARGET(task)->color.green = 0.0F;
            TARGET(task)->color.blue = 0.0F;
        }
        TARGET(task)->flash_timer += MOTION_STEP;
        if (TARGET(task)->flash_timer > 3 * GAME_TICKS_PER_SECOND) {
            TARGET(task)->flash_timer = 0.0F;
            TARGET(task)->state->flashing = 0;
        }
    }
    if (TARGET(task)->state->completed) {
        /* @bug a completed target of group 0 passes -1, and the original
         * sets target_status[-1] */
        mark_target_complete(TARGET(task)->object->group - 1);
    }

#ifdef NONMATCHING
    /* Only the stage matrix reaches targets through these two parents.
     * The draw applies a swaying anchor separately. */
    Task *area = task->parent;
    Task *targets = area ? area->parent : 0;
    int fixed = targets && area->update == update_target_area &&
                targets->id == TASK_TARGETS && targets->parent &&
                targets->parent->id == TASK_STAGE;
    if (!reuse_stage_matrix(task, fixed)) {
        njGetMatrix(MATRIX_ARG(task->matrix));
    }
#else
    TARGET(task)->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(TARGET(task)->task.matrix));
#endif
    if (distance < COMMAND_DISTANCE_SQ) {
        create_command(
            &TARGET(task)->task, (CommandCallback)draw_target_command,
            (CommandInit)init_target_command,
            (CommandCallback)destroy_target_command, sizeof(TargetCommand));
    }
}

void draw_stage_target(Task *task)
{
    int state, show, enabled;

#ifdef NONMATCHING
    if (!TARGET(task)->state) {
        return;
    }
#endif
    if (camera_distance_squared(&TARGET(task)->position) > DRAW_DISTANCE_SQ) {
        return;
    }
    if (!in_view_b(&TARGET(task)->position)) {
        return;
    }

#ifdef NONMATCHING
    begin_prop_draw(task);
#endif
    if (TARGET(task)->state->flashing == 1) {
        njControl3D(NJD_CONTROL_3D_CONSTANT_ATTR |
                    NJD_CONTROL_3D_CONSTANT_MATERIAL);
        set_constant_material(&TARGET(task)->color);
        njSetConstantAttr(-1, NJD_FST_IL);
    } else {
        njControl3D(0);
    }

    njPushMatrixEx();
    /* target_anchor_matrix gives a state only while the anchor's prop
     * sways unsettled. in state 0, REACTIVE_IDLE, the target moves with the
     * swaying prop. a later state means a reaction began mid-sway, and the
     * target hides. otherwise it draws without the prop's matrix */
    state = target_anchor_matrix(&TARGET(task)->anchor_matrix,
                                 TARGET(task)->anchor);
    if (state == 0) {
        njMultiMatrix(0, MATRIX_ARG(TARGET(task)->anchor_matrix));
        njMultiMatrix(0, MATRIX_ARG(TARGET(task)->transform));
    } else if (state > 0) {
        scale_matrix(0.0F, 0.0F, 0.0F);
    }

    njSetTexture(TARGET(task)->textures);
#if defined(DREAMCAST) && SHINE_SCENERY
    graffiti_target_draw(TARGET(task)->state->model);
#else
    if (TARGET(task)->state->model) {
        njCnkSimpleDrawObject(TARGET(task)->state->model);
    }
#endif
    njPopMatrixEx();

    show = 0;
    enabled = 0;
    if (!attract_playback && !queue_busy) {
        enabled = 1;
    }
    if (enabled && find_task(TASK_HUD_ROOT)) {
        show = 1;
    }
    if (show && !TARGET(task)->state->completed &&
        !TARGET(task)->state->active) {
        StageObject *object;

        njControl3D(0);
        njPushMatrixEx();
        object = TARGET(task)->state->object;
        translate(object->marker.x, object->marker.y, object->marker.z);
        njUnitRotPortion(0);
        object = TARGET(task)->state->object;
        scale_matrix(object->scale.x, -object->scale.y, -object->scale.z);
        draw_motion(TARGET(task)->model, TARGET(task)->motion,
                    TARGET(task)->frame, MESH_SIMPLE);
        njPopMatrixEx();
    }
#ifdef NONMATCHING
    end_prop_draw(task);
#endif
}

#undef TARGET

#pragma opt_common_subs reset
void init_target_command(StageTarget *target, TargetCommand *command)
{
    command->target = target;
    command->frame = target->frame;
    command->color = target->color;
    command->flashing = target->state->flashing;
    command->completed = target->state->completed;
}

void destroy_target_command(TargetCommand *command)
{
    (void)command;
}

void draw_target_command(TargetCommand *command)
{
    StageTarget *target = command->target;

    if (!stage_in_range(target->position.x, target->position.z)) {
        return;
    }
    if (!in_view_a(&target->position)) {
        return;
    }

    if (command->flashing == 1) {
        njControl3D(NJD_CONTROL_3D_CONSTANT_ATTR |
                    NJD_CONTROL_3D_CONSTANT_MATERIAL);
        set_constant_material(&command->color);
        njSetConstantAttr(-1, NJD_FST_IL);
    } else {
        njControl3D(0);
    }
    njSetTexture(target->textures);
    if (target->state->model) {
        njCnkSimpleDrawObject(target->state->model);
    }
}
