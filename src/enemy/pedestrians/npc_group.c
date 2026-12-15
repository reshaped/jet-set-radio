#include "enemy/pedestrians/npc_route.h"
#include "camera/view_commands.h"

Vec3 npc_player_direction;
float npc_inv_range;
float npc_far;
float npc_near;
float npc_inv_fade;
float npc_fade;
unsigned npc_command_count;

void destroy_npc_group(Task *task)
{
    free_effect_id(task->id);
}

void update_npc_group(Task *task)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        npc_player_direction = player->velocity;
        normalize_vector(&npc_player_direction);
    }
}

void draw_npc_group(Task *task)
{
    float scale;
    if (current_camera.angle != VIEW_CHASE_FOV) {
        scale = ((float)VIEW_CHASE_FOV / current_camera.angle) *
                npc_route_settings.fov_scale;
    } else {
        scale = 1.0F;
    }
    npc_near = npc_route_settings.near_distance * scale;
    npc_far = npc_route_settings.far_distance * scale;
    npc_fade = npc_route_settings.fade_distance * scale;
    npc_inv_range = 1.0F / (npc_far - npc_near);
    npc_inv_fade = 1.0F / npc_fade;
    npc_command_count = 0;
}
