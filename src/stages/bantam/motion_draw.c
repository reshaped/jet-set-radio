#include "ninja_memory.h"
#include "stages/bantam/motion.h"
#include "motion/motion.h"

typedef struct {
    Command command;
    TextureList *textures;
    Model *model;
    KeyMotion *motion;
    float frame;
} Stage5MotionCommand;

#define QUEUE_DISTANCE_SQ 360000.0F

void init_stage5_motion_command(Stage5Motion *prop, Stage5MotionCommand *cmd);
void draw_stage5_motion_command(Stage5MotionCommand *cmd);
void destroy_stage5_motion_command(Stage5MotionCommand *cmd);

void draw_stage5_motion(Stage5Motion *prop)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(prop->textures);
    draw_key_motion(prop->model, prop->motion, prop->frame);
    /* a train near the camera also queues its pose for replay */
    if (camera_distance_squared(&prop->position) < QUEUE_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_stage5_motion_command,
                       (CommandInit)init_stage5_motion_command,
                       (CommandCallback)destroy_stage5_motion_command,
                       sizeof(Stage5MotionCommand));
    }
}

void destroy_stage5_motion(Stage5Motion *prop)
{
    release_task_id(prop->task.id);
    stage5_motion_tasks[prop->track] = 0;
    free_body(prop->body);
    free_collision_group(prop->collision);
}

void stage5_motion_position(KeyMotion *motion, int frame, Vec3 *out)
{
    Vec3 position;
    int spline = 0;
    if (motion->interpolation >> KEY_INTERPOLATION_SHIFT) {
        spline = 1;
    }
    njSetCnkCurrentMotion(motion, (float)frame);
    njGetCnkMotionTranslate(&position, spline);
    out->x = position.x;
    out->y = position.y;
    out->z = position.z;
}

void stage5_motion_rotation(KeyMotion *motion, int frame, Angles *out)
{
    Angles rotation;
    int spline = 0;
    if (motion->interpolation >> KEY_INTERPOLATION_SHIFT) {
        spline = 1;
    }
    njSetCnkCurrentMotion(motion, (float)frame);
    njGetCnkMotionRotate(&rotation, spline);
    out->x = rotation.x;
    out->y = rotation.y;
    out->z = rotation.z;
}

void init_stage5_motion_command(Stage5Motion *prop, Stage5MotionCommand *cmd)
{
    cmd->model = prop->model;
    cmd->textures = prop->textures;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
    njMemCopy(cmd->command.matrix, prop->task.matrix,
              sizeof(cmd->command.matrix));
}

void draw_stage5_motion_command(Stage5MotionCommand *cmd)
{
    njControl3D(0);
    njSetTexture(cmd->textures);
    draw_key_motion(cmd->model, cmd->motion, cmd->frame);
}

void destroy_stage5_motion_command(Stage5MotionCommand *cmd)
{
}
