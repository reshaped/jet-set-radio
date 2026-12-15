#include "ninja_memory.h"
#include "stages/benten/motion.h"
#include "motion/motion.h"

#define QUEUE_DISTANCE_SQ 360000.0F

void draw_stage_motion(StageMotion *prop)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(prop->textures);
    draw_key_motion(prop->model, prop->motion, prop->frame);
    /* a train near the camera also queues its pose for replay */
    if (camera_distance_squared(&prop->position) < QUEUE_DISTANCE_SQ) {
        create_command(&prop->task, (CommandCallback)draw_stage_motion_command,
                       (CommandInit)init_stage_motion_command,
                       (CommandCallback)destroy_stage_motion_command,
                       sizeof(StageMotionCommand));
    }
}

void destroy_stage_motion(StageMotion *prop)
{
    release_task_id(prop->task.id);
    stage_motion_active[prop->track] = 0;
    stage_motion_tasks[prop->track] = 0;
    free_body(prop->body);
    free_collision_group(prop->collision);
}

void stage_motion_position(KeyMotion *motion, int frame, Vec3 *out)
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

void stage_motion_rotation(KeyMotion *motion, int frame, Angles *out)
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

int lower_trains_run(int cell)
{
    int enabled = 0;
    switch (cell) {
    case 15:
    case 32:
    case 33:
    case 43:
    case 44:
    case 45:
        enabled = 1;
        break;
    }
    return enabled;
}

void init_stage_motion_command(StageMotion *prop, StageMotionCommand *cmd)
{
    cmd->model = prop->model;
    cmd->textures = prop->textures;
    cmd->motion = prop->motion;
    cmd->frame = prop->frame;
    njMemCopy(cmd->command.matrix, prop->task.matrix,
              sizeof(cmd->command.matrix));
}

void draw_stage_motion_command(StageMotionCommand *cmd)
{
    njControl3D(0);
    njSetTexture(cmd->textures);
    draw_key_motion(cmd->model, cmd->motion, cmd->frame);
}

void destroy_stage_motion_command(StageMotionCommand *cmd)
{
}
