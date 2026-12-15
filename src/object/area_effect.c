/* the Kogane stage starts this effect where a skater enters a respawn
 * volume */
#include "timing.h"
#include "stages/stage_time.h"
#include "draw/matrix.h"
#include "event/attract.h"
#include "object/area_effect.h"
#include "effect/effect_motion.h"
#include "sound/playback.h"
#include "stages/group.h"

typedef struct {
    Task task;
    Model *model;
    Motion *motion;
    Vec3 position;
    float frame;
    SoundEffect *sound;
} AreaEffect;

typedef struct {
    Command command;
    Model *model;
    Motion *motion;
    float frame;
} AreaCommand;

void init_area_effect(AreaEffect *effect, void *arg);
void destroy_area_effect(AreaEffect *effect);
void update_area_effect(AreaEffect *effect);
void draw_area_effect(AreaEffect *effect);
void prepare_area_effect(AreaEffect *);
void init_area_command(Task *task, Command *entry);
void destroy_area_command(Command *entry);
void draw_area_command(AreaCommand *cmd);

Task *create_area_effect(Task *parent, Vec3 *contact)
{
    Task *result = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        result = create_task_with_arg(parent, (TaskCallback)update_area_effect,
                                      (TaskCallback)draw_area_effect,
                                      (TaskInit)init_area_effect,
                                      (TaskCallback)destroy_area_effect,
                                      sizeof(AreaEffect), id, contact, 0);
    }
    return result;
}

void init_area_effect(AreaEffect *effect, void *arg)
{
    Vec3 *contact = arg;
    AreaHeights heights = area_effect_heights;
    effect->model = player_effect_models[39];
    effect->motion = player_effect_motions[39];
    effect->position = *contact;
    effect->position.y = heights.y[get_stage_area()];
    effect->frame = 0;
    effect->sound = 0;
    if (!attract_playback) {
        effect->sound = play_effect(EFFECT_POSITIONAL, &effect->task, contact,
                                    BANK_STAGE_SHOT, 36, -1);
    }
    prepare_area_effect(effect);
}

void destroy_area_effect(AreaEffect *effect)
{
    release_task_id(effect->task.id);
}

void update_area_effect(AreaEffect *effect)
{
    effect->frame += 1.2F * MOTION_STEP;
    if (effect->frame > effect->motion->frames - 1) {
        effect->frame = 0;
        delete_task(&effect->task);
    } else {
        prepare_area_effect(effect);
    }

    if (effect->sound) {
        if (effect->sound->finished) {
            delete_task(&effect->sound->task);
            effect->sound = 0;
        } else {
            position_effect(effect->sound, &effect->position);
        }
    }
}

void draw_area_effect(AreaEffect *effect)
{
    apply_cell_lighting();
    njControl3D(0);
    draw_motion(effect->model, effect->motion, effect->frame, MESH_EASY);
}

void prepare_area_effect(AreaEffect *effect)
{
    njPushMatrixEx();
    translate(effect->position.x, effect->position.y, effect->position.z);
    scale_matrix(2, 2, 2);
    effect->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(effect->task.matrix));
    njPopMatrixEx();
    create_command(&effect->task, (CommandCallback)draw_area_command,
                   init_area_command, destroy_area_command,
                   sizeof(AreaCommand));
}

void init_area_command(Task *task, Command *entry)
{
    AreaEffect *effect = (AreaEffect *)task;
    AreaCommand *cmd = (AreaCommand *)entry;
    cmd->model = effect->model;
    cmd->motion = effect->motion;
    cmd->frame = effect->frame;
}

void destroy_area_command(Command *entry)
{
}

void draw_area_command(AreaCommand *cmd)
{
    njControl3D(0);
    draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
}
