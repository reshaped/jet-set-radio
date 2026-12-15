#include "timing.h"
#include "stages/motion_prop.h"
#include "draw/matrix.h"
#include "motion/mesh.h"
#include "stages/group.h"
#include "stages/kogane/spawn.h"

/* the offset of the texture ID's low byte in the polygon list of each of the
 * prop's models. each draw writes the frame there, so the frame picks the
 * texture */
#define TEXTURE_ID_OFFSET 14

/* the frame steps through textures 0 to LAST_TEXTURE, then wraps to 0 */
#define LAST_TEXTURE 15

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    unsigned char *texture_id;
    Vec3 position;
    Angles rotation;
    float frame;
    SoundEffect *sound;
    int reserved_sound, sound_id;
} TextureProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    unsigned char *texture_id;
    unsigned frame;
} TextureCommand;

void init_texture_prop(TextureProp *prop, StageObjectPlacement *placement);
void destroy_texture_prop(TextureProp *prop);
void update_texture_prop(TextureProp *prop);
void draw_texture_prop(TextureProp *prop);
void prepare_texture_prop(TextureProp *prop);
void init_texture_command(TextureProp *prop, TextureCommand *cmd);
void destroy_texture_command(TextureCommand *cmd);
void draw_texture_command(TextureCommand *cmd);

Task *create_stage2_texture_prop(Task *parent, StageObjectPlacement *placement,
                                 int sound)
{
    TextureProp *prop = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
    if (id >= 0) {
        prop = (TextureProp *)create_task_with_arg(
            parent, (TaskCallback)update_texture_prop,
            (TaskCallback)draw_texture_prop, (TaskInit)init_texture_prop,
            (TaskCallback)destroy_texture_prop, sizeof(TextureProp), id,
            placement, 0);
        if (prop) {
            prop->sound_id = sound;
        }
    }
    return (Task *)prop;
}

static inline void bind_texture_id(TextureProp *prop)
{
    prop->texture_id = prop->model->mesh->polygons;
    prop->texture_id += TEXTURE_ID_OFFSET;
}

void init_texture_prop(TextureProp *prop, StageObjectPlacement *placement)
{
    int i = placement->index;
    prop->state = 0;
    prop->placement = placement;
    prop->near_model = stage_object_models[i];
    prop->far_model = stage_object_lod_models ? stage_object_lod_models[i] : 0;
    prop->model = prop->near_model;
    prop->near_textures = stage_object_textures[i];
    prop->far_textures =
        stage_object_lod_textures ? stage_object_lod_textures[i] : 0;
    prop->textures = prop->near_textures;
    prop->lod_distance_squared = stage_object_lod_distance_squared;
    prop->model = stage_object_models[i];
    prop->textures = stage_object_textures[i];
    prop->position = placement->position;
    prop->rotation.x = placement->rotation.x;
    prop->rotation.y = placement->rotation.y;
    prop->rotation.z = placement->rotation.z;
    prop->frame = 0;
    bind_texture_id(prop);
    prop->sound_id = 1;
    prop->sound = 0;
}

void destroy_texture_prop(TextureProp *prop)
{
    release_task_id(prop->task.id);
    prop->placement->task = 0;
}

void update_texture_prop(TextureProp *prop)
{
    prop->frame += MOTION_STEP;
    if (prop->frame > LAST_TEXTURE) {
        prop->frame = 0;
    }
    prepare_texture_prop(prop);
}

void draw_texture_prop(TextureProp *prop)
{
    if (stage_in_range(prop->position.x, prop->position.z)) {
        apply_cell_lighting();
        *prop->texture_id = (int)prop->frame;
        apply_cell_lighting();
        njControl3D(NJD_CONTROL_3D_SHADOW);
        njSetTexture(prop->textures);
        njCnkEasyDrawObject(prop->model);
    }
}

void prepare_texture_prop(TextureProp *prop)
{
    float distance;
    if (prop->far_model) {
        if (camera_distance_squared(&prop->position) <
            prop->lod_distance_squared) {
            prop->model = prop->near_model;
            prop->textures = prop->near_textures;
            bind_texture_id(prop);
        } else {
            prop->model = prop->far_model;
            prop->textures = prop->far_textures;
            bind_texture_id(prop);
        }
    }
    distance = stage_reference_distance_sq(&prop->position);
    njPushMatrix(0);
    njTranslate(0, prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    prop->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(prop->task.matrix));
    njPopMatrix(1);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_texture_command,
                       (CommandInit)init_texture_command,
                       (CommandCallback)destroy_texture_command,
                       sizeof(TextureCommand));
    }
}

void init_texture_command(TextureProp *prop, TextureCommand *cmd)
{
    cmd->textures = prop->textures;
    cmd->model = prop->model;
    cmd->texture_id = prop->texture_id;
    cmd->frame = prop->frame;
}

void destroy_texture_command(TextureCommand *cmd)
{
}

void draw_texture_command(TextureCommand *cmd)
{
    *cmd->texture_id = cmd->frame;
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(cmd->textures);
    njCnkEasyDrawObject(cmd->model);
}
