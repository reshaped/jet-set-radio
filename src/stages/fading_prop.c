/* a model a reactive prop releases. it plays stage object model a's motion
 * once, fading out past frame FADE_START */
#include "timing.h"
#include "stages/motion_prop.h"
#include "draw/matrix.h"
#include "event/script_effects.h"
#include "stages/reactive_prop.h"

/* past motion frame FADE_START, the material's alpha offset falls by 1
 * every FADE_FRAMES motion frames */
#define FADE_START 16.0F
#define FADE_FRAMES 12.0F

enum FadingPropState {
    FADING_PROP_START,
    FADING_PROP_PLAY,
    FADING_PROP_REMOVE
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
} FadingProp;

void init_fading_prop(Task *task, void *arg);
void destroy_fading_prop(FadingProp *prop);
void update_fading_prop(FadingProp *prop);
void draw_fading_prop(FadingProp *prop);
void prepare_fading_prop(FadingProp *prop);
void init_fading_command(FadingProp *prop, PropCommand *cmd);
void destroy_fading_command(PropCommand *cmd);
void draw_fading_command(PropCommand *cmd);

Task *create_fading_prop(Task *parent, float x, float y, float z)
{
    FadingProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (FadingProp *)create_task_with_arg(
            parent, (TaskCallback)update_fading_prop,
            (TaskCallback)draw_fading_prop, init_fading_prop,
            (TaskCallback)destroy_fading_prop, sizeof(FadingProp), id, prop, 0);
        if (prop) {
            prop->position.x = x;
            prop->position.y = y;
            prop->position.z = z;
            /* rotation.x is stored three times. y and z keep the task's zero
             * fill */
            prop->rotation.x = 0;
            prop->rotation.x = 0;
            prop->rotation.x = 0;
            prop->model = stage_object_model_a;
            prop->motion = stage_object_motion_a;
            prop->textures = stage_object_texture_a;
            prop->frame = 0;
            prop->speed = MOTION_STEP;
            prop->sound_bank = BANK_STAGE_SHOT;
            prop->sound = 0;
        }
    }
    return (Task *)prop;
}

void init_fading_prop(Task *task, void *arg)
{
    FadingProp *prop = (FadingProp *)task;
    (void)arg;
    prop->state = FADING_PROP_START;
}

void destroy_fading_prop(FadingProp *prop)
{
    release_task_id(prop->task.id);
}

void update_fading_prop(FadingProp *prop)
{
    float last;
    switch (prop->state) {
    case FADING_PROP_START:
        prop->state = FADING_PROP_PLAY;
        /* fall through */
    case FADING_PROP_PLAY:
        prop->frame += prop->speed;
        last = prop->motion->frames + -1.0F;
        if (prop->frame > last) {
            prop->frame = last;
            prop->state = FADING_PROP_REMOVE;
        }
        prepare_fading_prop(prop);
        break;
    case FADING_PROP_REMOVE:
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

static inline void fade_material(NinjaMaterial *material, float frame)
{
    if (frame > FADE_START) {
        material->alpha = -(frame + -FADE_START) / FADE_FRAMES;
        njControl3D(NJD_CONTROL_3D_SHADOW | NJD_CONTROL_3D_CNK_CONSTANT_ATTR |
                    NJD_CONTROL_3D_OFFSET_MATERIAL);
        njSetConstantAttr(-1, NJD_FST_UA);
        set_constant_material(material);
    } else {
        njControl3D(0);
    }
}

void draw_fading_prop(FadingProp *prop)
{
    NinjaMaterial material = fading_prop_material;
    if (stage_in_range(prop->position.x, prop->position.z) &&
        in_view_a(&prop->position)) {
        apply_cell_lighting();
        if (prop->model && prop->motion) {
            fade_material(&material, prop->frame);
            njSetTexture(prop->textures);
            draw_motion(prop->model, prop->motion, prop->frame, MESH_TOON);
        }
    }
}

void prepare_fading_prop(FadingProp *prop)
{
    float distance = stage_reference_distance_sq(&prop->position);
    njPushMatrix(0);
    njTranslate(0, prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrix(1);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_fading_command,
                       (CommandInit)init_fading_command,
                       (CommandCallback)destroy_fading_command,
                       sizeof(PropCommand));
    }
}

void init_fading_command(FadingProp *prop, PropCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
}

void destroy_fading_command(PropCommand *cmd)
{
}

void draw_fading_command(PropCommand *cmd)
{
    NinjaMaterial material = fading_prop_command_material;
    njControl3D(0);
    if (cmd->model && cmd->motion) {
        fade_material(&material, cmd->frame);
        njSetTexture(cmd->textures);
        draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
    }
}
