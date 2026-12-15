/* a VehicleCommand records a patrol car's or sedan's draw for the command
 * history. a set detail holds the detail model's frame, x and z rotation and
 * position. the command frees detail */
#ifndef JGR_VEHICLE_COMMAND_H
#define JGR_VEHICLE_COMMAND_H

#include "textures/texture.h"
#include "motion/motion.h"
#include "task/queue.h"
#include "task/pool.h"

typedef struct {
    float frame;
    int x, z;
    Vec3 position;
} VehicleDetail;

typedef struct {
    Command command;
    TextureList *textures;
    Model *model, *part;
    Motion *motion, *layer, *part_motion;
    float frame, layer_frame, part_frame;
    VehicleDetail *detail;
    unsigned type;
} VehicleCommand;

static inline void capture_vehicle_detail(VehicleCommand *cmd, float *frame,
                                          Angles *rotation, Vec3 *position)
{
    cmd->detail = allocate_block(sizeof(VehicleDetail));
#ifdef NONMATCHING
    if (!cmd->detail) {
        return;
    }
#endif
    cmd->detail->frame = *frame;
    cmd->detail->x = rotation->x;
    cmd->detail->z = rotation->z;
    cmd->detail->position = *position;
}

#endif
