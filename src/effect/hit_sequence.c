#include "effect/hit.h"
#include "timing.h"
#include "player/player_sound.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "effect/effect_motion.h"
#include "draw/material.h"

#define HIT_FADE_TICKS 4.0F

typedef struct {
    Task task;
    int player_id;
    Model *model;
    Motion *motion;
    float frame, remaining;
} HitEffect;

typedef struct {
    Command command;
    Model *model;
    Motion *motion;
    float frame, remaining;
} HitCommand;

void init_hit_effect(Task *task, void *arg);
void update_hit_effect(Task *task);
void draw_hit_effect(Task *task);
void capture_hit_effect(Task *task, Command *command);
void render_hit_effect(Command *command);

void init_hit_sequence(Task *task, void *arg)
{
    ((HitSequence *)task)->player_id = (int)arg;
    ((HitSequence *)task)->remaining = 3 * GAME_TICKS_PER_SECOND;
    ((HitSequence *)task)->age = 0;
    if (((HitSequence *)task)->player_id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE,
                        ((HitSequence *)task)->player_id);
    }
}

void update_hit_sequence(Task *task)
{
    HitSequence *seq = (HitSequence *)task;
    unsigned i;
    Task *parent;
    Player *player = (Player *)task->parent;

    /* @bug the sequence's parent is the HUD root, a RootTask, not a Player.
     * Player.state lies just past a RootTask, so both arms test the word
     * after the HUD root as the skater's state */
#ifdef NONMATCHING
    if (!player) {
        delete_task(task);
        return;
    }
#endif
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        /* the original runs the rest of the tick past delete_task */
#ifdef NONMATCHING
        return;
#endif
    }
    seq->remaining--;
    if (seq->remaining <= 0 || player->state == PLAYER_STATE_GRAFFITI) {
        delete_task(task);
        return;
    }
    for (i = 0; i < HIT_SPAWNS; i++) {
        if (seq->age == hit_spawn_ages[i]) {
            int id;
            parent = find_task(TASK_HUD_ROOT);
            id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                   TASK_PLAYER_EFFECT_LAST);
            if (id >= 0 && parent) {
                create_task_with_arg(parent, update_hit_effect, draw_hit_effect,
                                     init_hit_effect, 0, sizeof(HitEffect), id,
                                     (void *)seq->player_id, 0);
            }
        }
    }
    seq->age++;
}

void init_hit_effect(Task *task, void *arg)
{
    HitEffect *effect = (HitEffect *)task;
    effect->player_id = (int)arg;
    effect->frame = 0;
    effect->model = player_effect_models[EFFECT_HIT_SEQUENCE];
    effect->motion = player_effect_motions[EFFECT_HIT_SEQUENCE];
    effect->remaining = effect->motion->frames;
    /* the original passes find_task's result unchecked */
#ifdef NONMATCHING
    {
        Player *target = (Player *)find_task(effect->player_id);
        if (target) {
            player_voice_15(target);
        }
    }
#else
    player_voice_15((Player *)find_task(effect->player_id));
#endif
    if (effect->player_id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, effect->player_id);
    }
}

void update_hit_effect(Task *task)
{
    HitEffect *effect = (HitEffect *)task;
    Player *player = (Player *)find_task(effect->player_id);
    if (player) {
        Vec3 to, from;
        int yaw, pitch;
        from = player->points[PLAYER_POINT_HIT_START];
        to = player->points[PLAYER_POINT_HIT_END];
        yaw = game_angle(to.x - from.x, to.z - from.z);
        pitch = game_angle(from.y - to.y, horizontal_distance(&from, &to));
        njPushMatrixEx();
        njTranslateEx(&from);
        rotate_y(yaw);
        rotate_x(pitch);
        scale_matrix(0.5F, 0.5F, 0.5F);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();

        if (advance_motion(effect->motion, &effect->frame, MOTION_STEP,
                           MOTION_CLAMP)) {
            delete_task(task);
            return;
        }
        effect->remaining -= effect->remaining > 0.0F;
        create_command(task, render_hit_effect, capture_hit_effect, 0,
                       sizeof(HitCommand));
    }
}

/* remaining counts down from the motion's frame count, one a tick. below
 * HIT_FADE_TICKS the offset material lowers alpha, by 1 once remaining
 * reaches 0 */
#define DRAW_HIT(effect)                                                       \
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {            \
        NinjaMaterial color;                                                   \
        color.blue = color.green = color.red = color.alpha = 0.0F;             \
        if ((effect)->remaining < HIT_FADE_TICKS) {                            \
            color.alpha = (effect)->remaining / HIT_FADE_TICKS + -1.0F;        \
            njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |                       \
                        NJD_CONTROL_3D_CNK_CONSTANT_ATTR);                     \
            njSetConstantAttr(~0U, NJD_FST_UA);                                \
            set_constant_material(&color);                                     \
        } else {                                                               \
            njControl3D(0);                                                    \
        }                                                                      \
        draw_motion((effect)->model, (effect)->motion, (effect)->frame,        \
                    MESH_TOON);                                                \
    }

void draw_hit_effect(Task *task)
{
    DRAW_HIT((HitEffect *)task)
}

void capture_hit_effect(Task *task, Command *command)
{
    HitEffect *effect = (HitEffect *)task;
    HitCommand *cmd = (HitCommand *)command;
    cmd->model = effect->model;
    cmd->motion = effect->motion;
    cmd->frame = effect->frame;
    cmd->remaining = effect->remaining;
}

void render_hit_effect(Command *command)
{
    DRAW_HIT((HitCommand *)command)
}
