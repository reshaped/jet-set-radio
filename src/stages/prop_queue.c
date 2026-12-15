#include "draw/chunk_light.h"
#include "stages/draw.h"
#include "task/queue.h"

typedef struct {
    Command command;
    /* nonzero draws toon meshes. queue_prop_draw always clears it */
    signed char toon;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame;
} QueuedProp;

void init_queued_prop(Task *task, QueuedProp *cmd);
void draw_queued_prop(QueuedProp *cmd);
void destroy_queued_prop(QueuedProp *cmd);

void queue_prop_draw(Task *task, TextureList *textures, Model *model,
                     Motion *motion, float frame)
{
    QueuedProp *cmd = (QueuedProp *)create_command(
        task, (CommandCallback)draw_queued_prop, (CommandInit)init_queued_prop,
        (CommandCallback)destroy_queued_prop, sizeof(QueuedProp));
    if (cmd) {
        cmd->toon = 0;
        cmd->textures = textures;
        cmd->model = model;
        cmd->motion = motion;
        cmd->frame = frame;
    }
}

void init_queued_prop(Task *task, QueuedProp *cmd)
{
    cmd->model = 0;
    cmd->textures = 0;
    cmd->motion = 0;
    cmd->frame = 0;
}

void draw_queued_prop(QueuedProp *cmd)
{
    if (cmd->model) {
        njControl3D(0);
        if (cmd->textures) {
            njSetTexture(cmd->textures);
        }
        if (cmd->motion) {
            if (!cmd->toon) {
                draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_EASY);
            } else {
                draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
            }
        } else if (!cmd->toon) {
            njCnkEasyDrawObject(cmd->model);
        } else {
            draw_toon_object(cmd->model);
        }
    }
}

void destroy_queued_prop(QueuedProp *cmd)
{
}
