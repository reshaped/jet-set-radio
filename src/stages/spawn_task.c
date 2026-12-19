#include "timing.h"
#include "stages/stage_parents.h"
#include "stages/spawn_task.h"
#include "draw/matrix.h"
#include "stages/spawn_event.h"

#if defined(DREAMCAST) && defined(NONMATCHING) && SHINE_SCENERY
#define SPAWN_TASK_FLAGS TASK_DEFER_MATRIX
#else
#define SPAWN_TASK_FLAGS 0
#endif

/* a StageSpawn's speed is in hundredths of a key, and its phase in
 * ten-thousandths of the motion */
#define SPEED_PER_KEY 100.0F
#define PHASE_PER_MOTION 10000.0F

Task *create_stage_spawn(Model *model, Model *far_model, KeyMotion *motion,
                         TextureList *textures, CollisionModel *group,
                         CollisionModel *body, const FollowShape *volume,
                         int sound, int angle, int pulse, StageSpawn *spawn,
                         float range)
{
    SpawnTask *child = 0;
    Task *parent;
    int id;
    if (!spawn->child && (parent = find_task(TASK_EVENT_MODELS)) &&
        (id = reserve_task_id(TASK_STAGE_SPAWN_FIRST, TASK_STAGE_SPAWN_LAST)) >=
            0) {
        child = (SpawnTask *)create_task_with_arg(
            parent, (TaskCallback)update_stage_spawn,
            (TaskCallback)draw_stage_spawn, (TaskInit)init_stage_spawn,
            (TaskCallback)destroy_stage_spawn, sizeof(SpawnTask), id,
            spawn->arg, SPAWN_TASK_FLAGS);
        if (child) {
            child->index = spawn->model;
            child->near_model = model;
            child->far_model = far_model;
            child->motion = motion;
            child->textures = textures;
            njPushMatrixEx();
            njUnitMatrix(0);
            child->group = 0;
            child->group_model = group;
            if (child->group_model &&
                child->group_model->type == COLLISION_MESH) {
                child->group = create_collision_group(child->group_model);
            }
            child->body = 0;
            child->body_model = body;
            if (child->body_model &&
                child->body_model->type != COLLISION_MESH) {
                child->body = create_body(8, 1, 0, child->body_model);
            }
            child->volume = 0;
            child->volume_data = volume;
            if (child->volume_data) {
                njPushMatrix(0);
                child->volume = create_follow_volume(child->volume_data);
                njPopMatrix(1);
            }
            njPopMatrixEx();
            child->has_pair = 0;
            if (pulse && has_spawn_pair(child->near_model)) {
                child->has_pair = 1;
                child->left = child->near_model->child->sibling->sibling
                                  ->sibling->sibling;
                child->right = child->near_model->child->sibling->sibling
                                   ->sibling->sibling->sibling;
            }
            child->pulse = PULSE_IDLE;
            child->scale = 1;
            child->sound_range_squared = range * range;
            child->sound_angle = angle;
            child->sound_id = sound;
            child->sound = 0;
            child->armed = 1;
            child->speed = spawn->speed * MOTION_STEP / SPEED_PER_KEY;
            child->frame =
                spawn->phase * (child->motion->frames / PHASE_PER_MOTION);
            child->spawn = spawn;
            spawn->child = &child->task;
        }
    }
    return (Task *)child;
}

int has_spawn_pair(Model *model)
{
    model = model->child;
    if (model) {
        unsigned count = 0;
        while (model) {
            model = model->sibling;
            count++;
        }
        if (count > 5) {
            return 1;
        }
    }
    return 0;
}

void activate_stage_spawn(Task *task)
{
    SpawnTask *child = (SpawnTask *)task;
    if (child->state == SPAWN_WAIT) {
        child->state = SPAWN_PLAY;
    }
}

void init_stage_spawn(SpawnTask *child, void *arg)
{
    child->mode = (unsigned)(unsigned long)arg;
    switch (child->mode) {
    case SPAWN_LOOP:
    case SPAWN_HOLD:
    case SPAWN_ONCE:
        child->state = SPAWN_PLAY;
        break;
    case SPAWN_TRIGGER_LOOP:
    case SPAWN_TRIGGER_HOLD:
    case SPAWN_TRIGGER_ONCE:
        child->state = SPAWN_WAIT;
        break;
    }
}

void destroy_stage_spawn(SpawnTask *child)
{
    if (child->group) {
        free_collision_group(child->group);
    }
    if (child->body) {
        free_body(child->body);
    }
    if (child->volume) {
        free_follow_volume(child->volume);
    }
    release_task_id(child->task.id);
}
