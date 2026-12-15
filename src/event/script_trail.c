#include "timing.h"
#include "event/script_effects.h"
#include "event/script_trail.h"
#include "draw/matrix.h"
#include "effect/effect_motion.h"
#include "sound/effect_ids.h"
#include "effect/effect_code.h"

Task *create_script_trail(KeyMotion *from_track, KeyMotion *to_track)
{
    int id = find_free_script_task_id();
    Task *parent = find_task(TASK_CAMERA_PARENT);
    ScriptTrail *trail = (ScriptTrail *)create_task(
        parent, (TaskCallback)update_script_trail,
        (TaskCallback)draw_script_trail, (TaskCallback)init_script_trail,
        (TaskCallback)destroy_script_trail, sizeof(ScriptTrail), id,
        TASK_WHEN_BUSY);
    script_trail_path.position = &trail->from;
    script_trail_path.target = &trail->to;
    trail->source = &script_trail_path;
    trail->from_track = from_track;
    trail->to_track = to_track;
    trail->sound =
        play_script_enemy_sound(&trail->task, &trail->from, PACK_EFFECT(9, 5));
    return &trail->task;
}

void init_script_trail(ScriptTrail *trail)
{
    trail->state = SCRIPT_TRAIL_START;
    trail->flags = 0;
    trail->texture = trail->tip_texture = 0;
    trail->from_track = 0;
    trail->to_track = 0;
    trail->from_frame = 0;
    trail->to_frame = 0;
    trail->sound = 0;
}

void destroy_script_trail(ScriptTrail *trail)
{
    /* unlike an enemy trail's, a script trail's ID is never an effect ID, so
     * this frees nothing */
    free_effect_id(trail->task.id);
}

#pragma opt_common_subs off
#pragma opt_propagation off
void update_script_trail(ScriptTrail *trail)
{
    float last;
    if (trail->flags & TRAIL_FINISHED) {
        return;
    }
    effect_position_key(trail->from_track, (int)trail->from_frame,
                        &trail->from);
    effect_position_key(trail->to_track, (int)trail->to_frame, &trail->to);
    trail->source->position = &trail->from;
    trail->source->target = &trail->to;
    if (trail->sound) {
        position_effect(trail->sound, &trail->from);
    }
    trail->from_frame += MOTION_STEP;
    last = trail->from_track->frames + -1.0F;
    if (trail->from_frame >= last) {
        trail->from_frame = last;
    }
    trail->to_frame += MOTION_STEP;
    last = trail->to_track->frames + -1.0F;
    if (trail->to_frame >= last) {
        trail->to_frame = last;
    }
    if (trail->from_frame == trail->from_track->frames + -1.0F &&
        trail->to_frame == trail->to_track->frames + -1.0F) {
        delete_task(&trail->task);
    }
    script_trail_states[trail->state](trail);
    njPushMatrixEx();
    trail->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(trail->task.matrix));
    njPopMatrixEx();
}
