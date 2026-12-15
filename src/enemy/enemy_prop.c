#include "timing.h"
#include "stages/view.h"
#include "draw/ninja_state.h"
#include "stages/draw.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "stages/resources.h"
#include "sound/playback.h"
#include "enemy/enemy_groups.h"
#include "enemy/enemy_impact.h"
#include "enemy/helicopter/helicopter.h"

enum PropState { PROP_START, PROP_PLAY, PROP_FINISH };

/* past frame PROP_FADE_FRAME, a prop's alpha falls by 1 over each
 * PROP_FADE_FRAMES frames */
#define PROP_FADE_FRAME 9.0F
#define PROP_FADE_FRAMES 5.0F

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Model *model;
    Motion *motion;
    float frame, speed;
    SoundEffect *sound;
    int reserved, unused_flag;
} EnemyProp;

typedef struct {
    Command command;
    Model *model;
    Motion *motion;
    float frame;
} EnemyPropCommand;

void init_enemy_prop(Task *task, void *arg);
void destroy_enemy_prop(Task *task);
void update_enemy_prop(EnemyProp *prop);
void draw_enemy_prop(EnemyProp *prop);
void prepare_enemy_prop(EnemyProp *);
void init_enemy_prop_command(Task *task, Command *entry);
void destroy_enemy_prop_command(Command *entry);
void draw_enemy_prop_command(Command *entry);

Task *create_enemy_prop(Task *parent, float x, float y, float z)
{
    EnemyProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (EnemyProp *)create_task_with_arg(
            parent, (TaskCallback)update_enemy_prop,
            (TaskCallback)draw_enemy_prop, init_enemy_prop, destroy_enemy_prop,
            sizeof(EnemyProp), id, prop, 0);
        if (prop) {
            prop->position.x = x;
            prop->position.y = y;
            prop->position.z = z;
            /* @bug all three stores write rotation.x, and none writes y or
             * z. those are zero only because create_task_with_arg clears a
             * new task */
            prop->rotation.x = 0;
            prop->rotation.x = 0;
            prop->rotation.x = 0;
            prop->model = stage_object_model_c;
            prop->motion = stage_object_motion_c;
            prop->frame = 0;
            prop->speed = MOTION_STEP;
            prop->unused_flag = 1;
            prop->sound = 0;
        }
    }
    return (Task *)prop;
}

void init_enemy_prop(Task *task, void *arg)
{
    EnemyProp *prop = (EnemyProp *)task;
    prop->state = PROP_START;
}

void destroy_enemy_prop(Task *task)
{
    EnemyProp *prop = (EnemyProp *)task;
    release_task_id(prop->task.id);
}

void update_enemy_prop(EnemyProp *prop)
{
    switch (prop->state) {
    case PROP_START:
        prop->state = PROP_PLAY;
        /* fall through */
    case PROP_PLAY:
        prop->frame += prop->speed;
        if (prop->frame > prop->motion->frames + -1.0F) {
            prop->frame = prop->motion->frames + -1.0F;
            prop->state = PROP_FINISH;
        }
        prepare_enemy_prop(prop);
        break;
    case PROP_FINISH:
        delete_task(&prop->task);
        break;
    }
    if (prop->sound) {
        if (prop->sound->finished) {
            delete_task(&prop->sound->task);
            prop->sound = 0;
        } else {
            position_effect(prop->sound, &prop->position);
        }
    }
}

static inline void set_prop_fade(NinjaMaterial *color, float frame)
{
    if (frame > PROP_FADE_FRAME) {
        color->alpha = -(frame + -PROP_FADE_FRAME) / PROP_FADE_FRAMES;
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        set_constant_material(color);
    } else {
        njControl3D(0);
    }
}

void draw_enemy_prop(EnemyProp *prop)
{
    NinjaMaterial color = enemy_prop_material;
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        if (prop->model && prop->motion) {
            set_prop_fade(&color, prop->frame);
            draw_motion(prop->model, prop->motion, prop->frame, MESH_EASY);
        }
    }
}

void prepare_enemy_prop(EnemyProp *prop)
{
    float distance_sq = stage_reference_distance_sq(&prop->position);

    njPushMatrix(0);
    njTranslate(0, prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrix(1);
    if (distance_sq < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, draw_enemy_prop_command,
                       init_enemy_prop_command, destroy_enemy_prop_command,
                       sizeof(EnemyPropCommand));
    }
}

void init_enemy_prop_command(Task *task, Command *entry)
{
    EnemyProp *prop = (EnemyProp *)task;
    EnemyPropCommand *command = (EnemyPropCommand *)entry;
    command->model = prop->model;
    command->motion = prop->motion;
    command->frame = prop->frame;
}

void destroy_enemy_prop_command(Command *entry)
{
}

void draw_enemy_prop_command(Command *entry)
{
    EnemyPropCommand *command = (EnemyPropCommand *)entry;
    NinjaMaterial color = enemy_prop_command_material;
    njControl3D(0);
    if (command->model && command->motion) {
        set_prop_fade(&color, command->frame);
        draw_motion(command->model, command->motion, command->frame, MESH_EASY);
    }
}
