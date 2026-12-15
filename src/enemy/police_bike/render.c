#include "player/player.h"
#include "enemy/enemy_resources.h"
#include "draw/matrix.h"
#include "motion/enemy_view.h"
#include "motion/vector.h"
#include "enemy/police_bike/police_bike.h"
#include "stages/draw.h"
#include "stages/group.h"
#include "stages/stage_targets.h"
#include "motion/layers.h"
#include "motion/shadow.h"
#include "task/pool.h"
#include "task/queue.h"
#include "motion/mesh.h"

/* the command retains type's enemy bank, whose models it draws, from
 * init_vehicle_command_police_bike until destroy_vehicle_command_police_bike */
typedef struct {
    Command command;
    TextureList *textures;
    Model *model, *part;
    Motion *motion, *layer, *part_motion;
    float frame, layer_frame, part_frame;
    unsigned type;
} PoliceBikeCommand;

void init_vehicle_command_police_bike(Task *task, Command *entry);
void destroy_vehicle_command_police_bike(Command *entry);
void draw_vehicle_command_police_bike(Command *entry);

/* update_police_bike also records the bike's pose in a command, which a
 * replay draws when it shows that tick. it records none while ENEMY_HIDDEN
 * or VEHICLE_ACTION_COMPLETE is set */
void update_police_bike(PoliceBike *v)
{
    EnemyTask *enemy = v->driver->enemy;

    if (enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    update_vehicle_ground_police_bike(v);
    apply_action_police_bike(v);
    update_vehicle_police_bike(v);
    njPushMatrixEx();
    njTranslateEx(&enemy->position);
    rotate_y(v->rotation.y);
    rotate_x(-v->rotation.x);
    rotate_z(-v->rotation.z);
    v->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(v->task.matrix));
    register_vehicle_police_bike(v);
    njPopMatrixEx();
    /* the trail follows two joints of police_bike_models[0]. while the bike
     * is culled, or once update_vehicle_detail_police_bike swaps that model,
     * v->points stay where they were */
    if (!(enemy->flags & VEHICLE_CULLED) && v->model == police_bike_models[0]) {
        motion_points(v->model, v->baked, 0, &police_bike_joint_targets);
        v->points[0] = police_bike_joint_targets->dst[0];
        v->points[1] = police_bike_joint_targets->dst[1];
    }
    v->previous_heading = enemy->rotation.y;
    if (!(enemy->flags & (ENEMY_HIDDEN | VEHICLE_ACTION_COMPLETE))) {
        if (njDistanceP2P(&enemy->position, &enemy->player->position) <
            RECORD_RANGE) {
            create_command(&v->task, draw_vehicle_command_police_bike,
                           init_vehicle_command_police_bike,
                           destroy_vehicle_command_police_bike,
                           sizeof(PoliceBikeCommand));
        }
        add_target_contact(&enemy->position);
    }
}

void draw_police_bike(PoliceBike *v)
{
    int mode, fade;
    EnemyTask *enemy = v->driver->enemy;
    Model *model;

    if (enemy->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    fade = set_enemy_fade(&police_bike_bounds, police_bike_drive.near_range,
                          police_bike_drive.far_range);
    if (fade == ENEMY_CULLED) {
        enemy->flags |= VEHICLE_CULLED;
        if (enemy->flags & ENEMY_STOP_REQUEST) {
            enemy->flags |= ENEMY_DEPARTED;
        }
        return;
    }
    enemy->flags &= ~VEHICLE_CULLED;
    if (fade == ENEMY_FULL_DETAIL) {
        model = v->model;
        mode = MESH_TOON;
        set_mesh_rotation(0);
        draw_motion(v->shadow, v->baked, 0, MESH_ROTATED);
    } else {
        model = v->secondary;
        mode = MESH_EASY;
    }
    njSetTexture(v->textures);
    draw_motion(model, v->baked, 0, mode);
    update_motion_trail(v->trail, v->points, 0);
    if (v->part_motion) {
        njSetTexture(v->part_textures);
        draw_motion(v->part, v->part_motion, v->part_frame, MESH_EASY);
    }
}

void init_vehicle_command_police_bike(Task *task, Command *entry)
{
    PoliceBike *v = (PoliceBike *)task;
    PoliceBikeCommand *cmd = (PoliceBikeCommand *)entry;
    cmd->textures = v->textures;
    cmd->model = v->model;
    cmd->motion = v->motion;
    cmd->layer = v->layer;
    cmd->frame = v->frame;
    cmd->layer_frame = v->layer_frame;
    cmd->part = v->part;
    cmd->part_motion = v->part_motion;
    cmd->part_frame = v->part_frame;
    cmd->type = v->driver->enemy->type;
    retain_enemy_bank(cmd->type);
}

void destroy_vehicle_command_police_bike(Command *entry)
{
    PoliceBikeCommand *cmd = (PoliceBikeCommand *)entry;
    release_enemy_bank(cmd->type);
}

void draw_vehicle_command_police_bike(Command *entry)
{
    PoliceBikeCommand *cmd = (PoliceBikeCommand *)entry;
    float depth;

    if (sphere_depth_visible(&police_bike_bounds.center,
                             police_bike_bounds.radius, 500, &depth)) {
        njControl3D(0);
        njSetTexture(cmd->textures);
        if (cmd->layer) {
            draw_layered_motion(cmd->model, cmd->motion, cmd->frame, cmd->layer,
                                cmd->layer_frame, MESH_TOON);
        } else {
            draw_motion(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
        }
        if (cmd->part_motion) {
            njSetTexture(police_bike_part_texture);
            draw_motion(cmd->part, cmd->part_motion, cmd->part_frame,
                        MESH_EASY);
        }
    }
}
