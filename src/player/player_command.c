#include "draw/ninja_state.h"
#include "player/player_contact_motion.h"
#include "motion/mesh.h"
#include "player/player_command.h"
#include "task/pool.h"
#include "stages/stage_targets.h"
#include "collision/model.h"

void init_player_command(Player *player, PlayerCommand *draw)
{
    draw->textures = player->textures;
    draw->model = player->model;
    draw->pose = copy_motion_pose(draw->model, player->current_pose);
#ifdef NONMATCHING
    if (!draw->pose) {
        cancel_command(&draw->command);
        return;
    }
#endif
    draw->overlay = player->overlay_model;
    if (player->stage_target) {
        draw->target_textures = player->stage_target_textures;
        draw->target_model = player->stage_target->model;
    } else {
        draw->target_textures = 0;
        draw->target_model = 0;
    }
}

void destroy_player_command(PlayerCommand *draw)
{
    syFree(draw->pose);
}

void draw_player_command(PlayerCommand *draw)
{
    if (origin_visible(PLAYER_CULL_RADIUS, PLAYER_DRAW_DISTANCE)) {
        njControl3D(0);
        njSetTexture(draw->textures);
        draw_pose(draw->model, draw->pose, MESH_TOON);
        if (draw->overlay) {
            njControl3D(0);
            draw_pose(draw->overlay, draw->pose, MESH_SHADOW);
        }
        if (draw->target_model) {
            njControl3D(0);
            njSetTexture(draw->target_textures);
            draw_pose(draw->target_model, draw->pose, MESH_SIMPLE);
        }
    }
}

void set_player_velocity(Player *player, float x, float y, float z)
{
    Vec3 local, world;
    local.x = x;
    local.y = y;
    local.z = z;
    transform_point(&local, &world);
    player->velocity.x = world.x - player->position.x;
    player->velocity.y = world.y - player->position.y;
    player->velocity.z = world.z - player->position.z;
}
