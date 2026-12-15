/* the effect a reactive prop starts with its own motion. it plays stage
 * object model a's motion once, fading out past frame FADE_START */
#include "timing.h"
#include "stages/view.h"
#include "draw/ninja_state.h"
#include "stages/reactive_prop.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "stages/resources.h"
#include "object/prop_items.h"

enum PropEffectState {
    PROP_EFFECT_START,
    PROP_EFFECT_PLAY,
    PROP_EFFECT_REMOVE
};

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame, speed;
    SoundEffect *sound;
    int reserved, sound_bank;
} PropEffect;

void init_prop_effect(Task *task, void *arg);
void destroy_prop_effect(Task *task);
void update_prop_effect(Task *task);
void draw_prop_effect(Task *task);
void prepare_prop_effect(Task *task);
void init_prop_effect_command(Task *task, Command *entry);
void destroy_prop_effect_command(Command *entry);
void draw_prop_effect_command(Command *entry);

#define EFFECT(task) ((PropEffect *)(task))

#define EFFECT_SCALE 1.5F
/* past motion frame FADE_START, the material's alpha offset falls by 1
 * every FADE_FRAMES motion frames */
#define FADE_START 50.0F
#define FADE_FRAMES 28.0F

Task *create_prop_effect(Task *parent, float x, float y, float z)
{
    PropEffect *effect = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);

    if (id >= 0) {
        effect = (PropEffect *)create_task_with_arg(
            parent, update_prop_effect, draw_prop_effect, init_prop_effect,
            destroy_prop_effect, sizeof(PropEffect), id, effect, 0);
        if (effect) {
            effect->position.x = x;
            effect->position.y = y;
            effect->position.z = z;
            /* rotation.x is stored three times. y and z keep the task's zero
             * fill */
            effect->rotation.x = 0;
            effect->rotation.x = 0;
            effect->rotation.x = 0;
            effect->model = stage_object_model_a;
            effect->motion = stage_object_motion_a;
            effect->textures = stage_object_texture_a;
            effect->frame = 0.0F;
            effect->speed = MOTION_STEP;
            effect->sound_bank = BANK_STAGE_SHOT;
            effect->sound = 0;
        }
    }
    return (Task *)effect;
}

void init_prop_effect(Task *task, void *arg)
{
    EFFECT(task)->state = PROP_EFFECT_START;
}

void destroy_prop_effect(Task *task)
{
    release_task_id(task->id);
}

void update_prop_effect(Task *task)
{
    switch (EFFECT(task)->state) {
    case PROP_EFFECT_START:
        EFFECT(task)->state = PROP_EFFECT_PLAY;
        /* fall through */
    case PROP_EFFECT_PLAY:
        EFFECT(task)->frame += EFFECT(task)->speed;
        if (EFFECT(task)->frame > EFFECT(task)->motion->frames + (-1.0F)) {
            EFFECT(task)->frame = EFFECT(task)->motion->frames + (-1.0F);
            EFFECT(task)->state = PROP_EFFECT_REMOVE;
        }
        prepare_prop_effect(task);
        break;
    case PROP_EFFECT_REMOVE:
        delete_task(task);
        break;
    }
    if (EFFECT(task)->sound) {
        if (EFFECT(task)->sound->finished) {
            delete_task(&EFFECT(task)->sound->task);
            EFFECT(task)->sound = 0;
        } else {
            position_effect(EFFECT(task)->sound, &EFFECT(task)->position);
        }
    }
}

static inline void set_prop_fade(float frame, NinjaMaterial *material)
{
    if (frame > FADE_START) {
        material->alpha = -(frame + (-FADE_START)) / FADE_FRAMES;
        njControl3D(NJD_CONTROL_3D_SHADOW | NJD_CONTROL_3D_CNK_CONSTANT_ATTR |
                    NJD_CONTROL_3D_OFFSET_MATERIAL);
        njSetConstantAttr(-1, NJD_FST_UA);
        set_constant_material(material);
    } else {
        njControl3D(0);
    }
}

void draw_prop_effect(Task *task)
{
    NinjaMaterial material = prop_effect_material;
    if (!stage_in_range(EFFECT(task)->position.x, EFFECT(task)->position.z)) {
        return;
    }
    if (!in_view_a(&EFFECT(task)->position)) {
        return;
    }
    apply_cell_lighting();
    if (EFFECT(task)->model && EFFECT(task)->motion) {
        set_prop_fade(EFFECT(task)->frame, &material);
        njSetTexture(EFFECT(task)->textures);
        draw_motion(EFFECT(task)->model, EFFECT(task)->motion,
                    EFFECT(task)->frame, MESH_TOON);
    }
}

void prepare_prop_effect(Task *task)
{
    float distance = stage_reference_distance_sq(&EFFECT(task)->position);
    njPushMatrix(0);
    njTranslate(0, EFFECT(task)->position.x, EFFECT(task)->position.y,
                EFFECT(task)->position.z);
    njRotateXYZ(0, EFFECT(task)->rotation.x, EFFECT(task)->rotation.y,
                EFFECT(task)->rotation.z);
    njScale(0, EFFECT_SCALE, EFFECT_SCALE, EFFECT_SCALE);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrix(1);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(task, draw_prop_effect_command, init_prop_effect_command,
                       destroy_prop_effect_command, sizeof(ReactiveCommand));
    }
}

void init_prop_effect_command(Task *task, Command *entry)
{
    PropEffect *prop = (PropEffect *)task;
    ReactiveCommand *cmd = (ReactiveCommand *)entry;
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_prop_effect_command(Command *entry)
{
}

void draw_prop_effect_command(Command *entry)
{
    ReactiveCommand *cmd = (ReactiveCommand *)entry;
    NinjaMaterial material = prop_command_material;
    njControl3D(0);
    if (cmd->model && cmd->motion) {
        set_prop_fade(cmd->frame, &material);
        njSetTexture(cmd->textures);
        draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
    }
}
