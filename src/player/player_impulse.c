#include "player/player_contact_motion.h"
#include "player/player.h"
#include "draw/matrix.h"
#pragma opt_common_subs off

void player_prepare_push(Player *player)
{
    Vec3 impulse;

    player->push = player->collision_offset;
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_y(player->impulse_angle);
    impulse.x = 0;
    impulse.y = 0;
    impulse.z = -player->impulse_speed;
    transform_vector(&impulse, &impulse);
    njPopMatrixEx();

    player->push.x += impulse.x;
    player->push.y += impulse.y;
    player->push.z += impulse.z;
    player->impulse_angle = 0;
    player->impulse_speed = 0;
    player->impulse_decay = 0;
}
