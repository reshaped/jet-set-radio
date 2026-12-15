#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "player/player.h"
#include "draw/matrix.h"

#pragma opt_common_subs off
#pragma opt_propagation off
void player_apply_impulse(Player *player)
{
    float speed, limit;
    int rotation, heading, half_turn;
    float (*current_matrix)[4];
    Vec3 v, forward, velocity, impulse;

    njPushMatrixEx();
    current_matrix = 0;
    njUnitMatrix(MATRIX_ARG(current_matrix));
    rotation = player->impulse_angle;
    rotate_y(rotation);
    v.x = 0;
    v.y = 0;
    v.z = -player->impulse_speed;
    transform_vector(&v, &impulse);
    njPopMatrixEx();

    njPushMatrixEx();
    current_matrix = 0;
    njUnitMatrix(MATRIX_ARG(current_matrix));
    rotation = player->angle_x;
    rotate_x(rotation);
    rotation = player->angle_z;
    rotate_z(rotation);
    heading = player->angle;
    half_turn = ANGLE_HALF_TURN;
    rotation = heading + half_turn;
    rotate_y(rotation);
    v.x = 0;
    v.y = 0;
    v.z = 1;
    transform_vector(&v, &forward);
    v.x = 0;
    v.y = 0;
    v.z = player->speed;
    transform_vector(&v, &velocity);
    njPopMatrixEx();

    njAddVector(&velocity, &impulse);
    speed = normalize_vector(&velocity);
    if (njInnerProduct(&velocity, &forward) >= 0) {
        player->speed = speed;
    } else {
        player->speed = -speed;
    }

    if (player->speed > (limit = player->stats->speed_limit)) {
        player->speed = limit;
    }
    if (player->speed < (limit = -player->stats->speed_limit)) {
        player->speed = limit;
    }

    player->impulse_angle = 0;
    player->impulse_speed = 0;
    player->impulse_decay = 0;
}
