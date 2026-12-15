#include "timing.h"
#include "draw/ninja_state.h"
#include "effect/effect_skate.h"
#include "draw/material.h"
#include "effect/skate_trail.h"

/* a skate trail's last pose. its motion plays on while alpha falls from 1 to
 * 0 over half a second */
typedef struct {
    Task task;
    float alpha;
    int reserved;
    Vec3 position;
    int yaw, pitch;
    float scale;
    Model *model;
    Motion *motion;
    float frame;
} FadingTrail;

typedef struct {
    Command command;
    float alpha;
    Model *model;
    Motion *motion;
    float frame;
} FadeCommand;

void create_moving_wake(void *arg);
void capture_skate_trail(Task *task, Command *command);
void render_skate_trail(Command *command);
void init_fading_trail(Task *task, void *arg);
void update_fading_trail(Task *task);
void draw_fading_trail(Task *task);
void capture_fading_trail(Task *task, Command *command);
void render_fading_trail(Command *command);

#define TRAIL(task) ((SkateTrail *)(task))
#define FADE(task) ((FadingTrail *)(task))

void init_skate_trail(Task *task, void *arg)
{
    Vec3 position;
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    TRAIL(task)->side = (int)arg;
    TRAIL(task)->point = (int)arg + PLAYER_POINT_SKATE_A;
    position = ((Player *)task->parent)->position;
    TRAIL(task)->start = position;
    TRAIL(task)->position = position;
    TRAIL(task)->model = player_effect_models[EFFECT_SKATE_TRAIL];
    TRAIL(task)->motion = player_effect_motions[EFFECT_SKATE_TRAIL];
    TRAIL(task)->frame = 0;
    TRAIL(task)->active = 0;
    TRAIL(task)->remaining = -1;
}

/* the trail model's scale for each unit from the trail's start to its point */
#define SKATE_TRAIL_SCALE_PER_UNIT 0.05F

#define TRAIL_MOVING(trail, player)                                            \
    ((trail)->active && (trail)->remaining &&                                  \
     vector_distance(&(trail)->previous_player, &(player)->position) > 0.5F)

#define TRAIL_MATRIX(task, trail)                                              \
    njPushMatrixEx();                                                          \
    njTranslateEx(&(trail)->position);                                         \
    rotate_y((trail)->yaw);                                                    \
    rotate_x((trail)->pitch);                                                  \
    scale_matrix((trail)->scale, (trail)->scale, (trail)->scale);              \
    (task)->flags |= TASK_MATRIX;                                              \
    njGetMatrix(MATRIX_ARG((task)->matrix));                                   \
    njPopMatrixEx();                                                           \
    advance_motion((trail)->motion, &(trail)->frame, MOTION_STEP, MOTION_LOOP)

void update_skate_trail(Task *task)
{
    SkateTrail *trail = TRAIL(task);
    Player *player = (Player *)task->parent;
    /* the original reads the parent unchecked */
#ifdef NONMATCHING
    if (!player) {
        trail->visible = 0;
        return;
    }
#endif
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }
    if (player) {
        if (((player->action_motion_flags & PLAYER_MOTION_TRAIL_A) &&
             !trail->side) ||
            ((player->action_motion_flags & PLAYER_MOTION_TRAIL_B) &&
             trail->side)) {
            if (!trail->active) {
                if (player->action_motion_flags & PLAYER_MOTION_SHORT_TRAIL) {
                    trail->remaining = GAME_TICKS_PER_SECOND / 5;
                } else {
                    trail->remaining = -1;
                }
                trail->frame = 0;
                trail->start = trail->position;
            }
            trail->active = 1;
        } else {
            trail->active = 0;
        }

        if (TRAIL_MOVING(trail, player) && !player->in_water) {
            trail->start.x += player->position_delta.x;
            trail->start.y += player->position_delta.y;
            trail->start.z += player->position_delta.z;
            trail->position = *vec_at(player->points, trail->point);
            trail->yaw = game_angle(trail->position.x - trail->start.x,
                                    trail->position.z - trail->start.z);
            trail->pitch = game_angle(
                trail->start.y - trail->position.y,
                horizontal_distance(&trail->position, &trail->start));
            trail->scale = vector_distance(&trail->position, &trail->start) *
                           SKATE_TRAIL_SCALE_PER_UNIT;
            TRAIL_MATRIX(task, trail);
            if (trail->remaining > 0) {
                trail->remaining--;
            }
            create_command(task, render_skate_trail, capture_skate_trail, 0,
                           sizeof(SkateCommand));
            trail->visible = 1;
        } else {
            /* visible is still last tick's: the trail has just stopped showing
             */
            if (trail->visible) {
                Task *parent = find_task(TASK_HUD_ROOT);
                int id = find_free_task_id(TASK_PLAYER_EFFECT_FIRST,
                                           TASK_PLAYER_EFFECT_LAST);
                if (id >= 0 && parent) {
                    create_task_with_arg(parent, update_fading_trail,
                                         draw_fading_trail, init_fading_trail,
                                         0, sizeof(FadingTrail), id, task, 0);
                }
            }
            trail->position = *vec_at(player->points, trail->point);
            trail->visible = 0;
        }
        if (TRAIL_MOVING(trail, player) && player->in_water) {
            create_moving_wake(task);
        }
        trail->previous_player = player->position;
        trail->previous = trail->position;
    } else {
        trail->visible = 0;
    }
}

SKATE_CALLBACKS(SkateTrail, MESH_TOON, draw_skate_trail, capture_skate_trail,
                render_skate_trail)

void init_fading_trail(Task *task, void *arg)
{
    FADE(task)->alpha = 1;
    FADE(task)->model = player_effect_models[EFFECT_SKATE_TRAIL];
    FADE(task)->motion = player_effect_motions[EFFECT_SKATE_TRAIL];
    FADE(task)->position = TRAIL(arg)->position;
    FADE(task)->yaw = TRAIL(arg)->yaw;
    FADE(task)->pitch = TRAIL(arg)->pitch;
    FADE(task)->scale = TRAIL(arg)->scale;
    FADE(task)->frame = TRAIL(arg)->frame;
    if (TRAIL(arg)->task.parent->id == TASK_PLAYER) {
        setup_task_work(task, WORK_FOLLOW, TRAIL(arg)->task.parent->id);
    } else {
        setup_task_work(task, WORK_FOLLOW_AND_REPEAT,
                        TRAIL(arg)->task.parent->id);
    }
}

void update_fading_trail(Task *task)
{
    TRAIL_MATRIX(task, FADE(task));
    FADE(task)->alpha -= 1.0F / (0.5F * GAME_TICKS_PER_SECOND);
    if (FADE(task)->alpha <= 0) {
        delete_task(task);
    } else {
        create_command(task, render_fading_trail, capture_fading_trail, 0,
                       sizeof(FadeCommand));
    }
}

/* the offset material takes 1 - alpha off the model's diffuse alpha, and every
 * strip draws with alpha */
#define DRAW_FADE(trail)                                                       \
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {            \
        NinjaMaterial color;                                                   \
        color.alpha = (trail)->alpha + -1.0F;                                  \
        color.red = 0;                                                         \
        color.green = 0;                                                       \
        color.blue = 0;                                                        \
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |                           \
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);                         \
        njSetConstantAttr(~0U, NJD_FST_UA);                                    \
        set_constant_material(&color);                                         \
        draw_motion((trail)->model, (trail)->motion, (trail)->frame,           \
                    MESH_TOON);                                                \
    }

void draw_fading_trail(Task *task)
{
    DRAW_FADE(FADE(task))
}

void capture_fading_trail(Task *task, Command *command)
{
    FadingTrail *fade = FADE(task);
    FadeCommand *cmd = (FadeCommand *)command;
    cmd->alpha = fade->alpha;
    cmd->model = fade->model;
    cmd->motion = fade->motion;
    cmd->frame = fade->frame;
}

void render_fading_trail(Command *command)
{
    DRAW_FADE((FadeCommand *)command)
}
