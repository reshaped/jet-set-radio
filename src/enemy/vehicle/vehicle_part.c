#include "motion/enemy_view.h"
#include "draw/chunk_light.h"
#include "player/player.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "motion/mesh.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "stages/group.h"
#include "motion/shadow.h"
#include "task/queue.h"
#ifdef NONMATCHING
#include "midpoint.h"
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
_Bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius);
#endif
#endif

typedef struct {
    Command cmd;
    BoundingSphere *bounds;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame;
    unsigned type;
} VehiclePartCommand;

#define VEHICLE_COMMAND_RANGE 500.0F

void destroy_vehicle_part(Task *task)
{
    VehiclePart *part = (VehiclePart *)task;
    if (part->collision) {
        free_collision_group(part->collision);
    }
    if (part->front) {
        retire_motion_trail(part->front);
    }
    if (part->rear) {
        retire_motion_trail(part->rear);
    }
    free_effect_id(task->id);
}

void update_vehicle_part(Task *task)
{
    VehiclePart *part = (VehiclePart *)task;
    if (part->flags & ENEMY_DEPARTED) {
        return;
    }
    if (part->motion) {
        advance_motion(part->motion, &part->frame, 1.0F, MOTION_LOOP);
    }
    if (!part->initialized) {
        part->initialized = 1;
        njPushMatrixEx();
        njTranslateEx(&part->position);
        rotate_z(part->rotation.z);
        rotate_y(part->rotation.y);
        rotate_x(part->rotation.x);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        if (part->node) {
            part->collision = create_collision_group(part->node);
        }
        njPopMatrixEx();
    }
    if (!(part->flags & ENEMY_HIDDEN)) {
        if (part->collision) {
            register_group(part->collision, 0, task->id);
        }
        if (njDistanceP2P(&part->position,
                          &part->group->enemy->player->position) <
            VEHICLE_COMMAND_RANGE) {
            create_command(
                task, draw_vehicle_part_command, init_vehicle_part_command,
                destroy_vehicle_part_command, sizeof(VehiclePartCommand));
        }
    }
}

#define PART(task) ((VehiclePart *)(task))

static inline void draw_vehicle_extras(Task *task)
{
    if (PART(task)->shadow) {
        set_mesh_rotation(0);
        if (PART(task)->motion) {
            draw_motion(PART(task)->shadow, PART(task)->motion, 0.0F,
                        MESH_ROTATED);
        } else {
            draw_rotated_object(PART(task)->shadow);
        }
    }
    if (PART(task)->front) {
        update_motion_trail(PART(task)->front, PART(task)->front_offsets, 0);
    }
    if (PART(task)->rear) {
        update_motion_trail(PART(task)->rear, PART(task)->rear_offsets, 0);
    }
}

void draw_vehicle_part(Task *task)
{
    VehicleRanges *ranges;
    int detail;
    if (PART(task)->flags & ENEMY_DEPARTED) {
        return;
    }
    ranges = PART(task)->group->ranges;
    detail = set_enemy_detail_fade(PART(task)->bounds, ranges->near_range,
                                   ranges->middle_range, ranges->far_range);
#ifdef NONMATCHING
    /* the culled and hidden branches below change flags and the group's
     * count. a midpoint frame, drawn between ticks, skips them */
    if (port_is_midpoint() && (!detail || (PART(task)->flags & ENEMY_HIDDEN))) {
        return;
    }
#endif
    if (!detail) {
        PART(task)->flags |= VEHICLE_PART_CULLED;
        PART(task)->flags &= ~ENEMY_HIDDEN;
        if (PART(task)->group->enemy->flags & ENEMY_STOP_REQUEST) {
            PART(task)->flags |= ENEMY_DEPARTED;
            --PART(task)->group->remaining_parts;
        }
        return;
    }
    if (PART(task)->flags & ENEMY_HIDDEN) {
        if (PART(task)->group->enemy->flags & ENEMY_STOP_REQUEST) {
            PART(task)->flags |= ENEMY_DEPARTED;
            --PART(task)->group->remaining_parts;
        }
        return;
    }
    PART(task)->flags &= ~VEHICLE_PART_CULLED;
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
    if (!PART(task)->front && !PART(task)->rear &&
        scene_wall_hides_sphere(
            PART(task)->bounds->center.x, PART(task)->bounds->center.y,
            PART(task)->bounds->center.z, PART(task)->bounds->radius)) {
        return;
    }
#endif
    njSetTexture(PART(task)->textures);
    if (detail == ENEMY_FULL_DETAIL) {
        if (PART(task)->motion) {
            draw_motion(PART(task)->model, PART(task)->motion,
                        PART(task)->frame, MESH_TOON);
        } else {
            draw_toon_object(PART(task)->model);
        }
        draw_vehicle_extras(task);
    } else if (detail == ENEMY_LOW_DETAIL) {
        if (PART(task)->motion) {
            draw_motion(PART(task)->secondary, PART(task)->motion,
                        PART(task)->frame, MESH_TOON);
        } else {
            draw_toon_object(PART(task)->secondary);
        }
        draw_vehicle_extras(task);
    } else if (PART(task)->motion) {
        draw_motion(PART(task)->secondary, PART(task)->motion,
                    PART(task)->frame, MESH_EASY);
    } else {
        njCnkEasyDrawObject(PART(task)->secondary);
    }
}

void init_vehicle_part_command(Task *task, Command *entry)
{
    VehiclePart *part = (VehiclePart *)task;
    VehiclePartCommand *cmd = (VehiclePartCommand *)entry;
    cmd->bounds = part->bounds;
    cmd->textures = part->textures;
    cmd->model = part->model;
    cmd->motion = part->motion;
    cmd->frame = part->frame;
    cmd->type = part->group->enemy->type;
    retain_enemy_bank(cmd->type);
}

void destroy_vehicle_part_command(Command *entry)
{
    VehiclePartCommand *cmd = (VehiclePartCommand *)entry;
    release_enemy_bank(cmd->type);
}

void draw_vehicle_part_command(Command *entry)
{
    VehiclePartCommand *cmd = (VehiclePartCommand *)entry;
    float depth;
    if (sphere_depth_visible(&cmd->bounds->center, cmd->bounds->radius,
                             VEHICLE_COMMAND_RANGE, &depth)) {
        njControl3D(0);
        njSetTexture(cmd->textures);
        if (cmd->motion) {
            draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
        } else {
            draw_toon_object(cmd->model);
        }
    }
}
