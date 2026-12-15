#include "timing.h"
#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "player/player.h"
#include "draw/matrix.h"

/* fill input with dx, dy and dz, each through the float component. then
 * transform input into result by the current matrix */
#define TRANSFORM_COMPONENTS(input, result, dx, dy, dz)                        \
    do {                                                                       \
        Vec3 *dest = &(result);                                                \
        float component;                                                       \
        component = (dx);                                                      \
        (input).x = component;                                                 \
        component = (dy);                                                      \
        (input).y = component;                                                 \
        component = (dz);                                                      \
        (input).z = component;                                                 \
        transform_vector(&(input), dest);                                      \
    } while (0)

#pragma opt_common_subs off
#pragma opt_propagation off
void player_resolve_push(Player *player)
{
    Vec3 velocity, surface_direction, forward, input;
    Vec3 *displacement, *offset, *motion;
    float push, speed, surface_speed, dot;
    float (*current_matrix)[4];
    int half_turn, heading, angle;

    player->resume_action_override = 0;
    njPushMatrixEx();
    current_matrix = 0;
    njUnitMatrix(MATRIX_ARG(current_matrix));
    /* the heading's reverse, built in three locals */
    half_turn = ANGLE_HALF_TURN;
    heading = player->angle;
    angle = heading + half_turn;
    rotate_y(angle);
    TRANSFORM_COMPONENTS(input, velocity, 0, 0, player->speed);
    TRANSFORM_COMPONENTS(input, forward, 0, 0, 1);
    njPopMatrixEx();

    displacement = &player->push;
    push = njScalor(displacement);
    velocity.x += player->push.x;
    velocity.y = player->push.y + velocity.y;
    velocity.z = player->push.z + velocity.z;
    motion = &velocity;
    speed = normalize_vector(motion);
    offset = &player->collision_offset;
    surface_direction = *offset;
    surface_speed = normalize_vector(&surface_direction);

    if (surface_speed > SPEED_KMH(10)) {
        player->impulse_angle = 0;
        player->impulse_speed = 0;
        player->impulse_decay = 0;
        if (speed < SPEED_KMH(5)) {
            player->speed = 0;
        } else {
            dot = njInnerProduct(&surface_direction, &velocity);
            if (dot > 0.5F) {
                if (speed > surface_speed) {
                    player->speed = speed - surface_speed;
                } else {
                    player->speed = 0;
                }
            } else if (dot < -0.5F) {
                player->speed = 0;
            } else {
                player->speed = 0;
                player->resume_action_override = RESUME_LAND_DROP;
            }
        }
    } else {
        dot = njInnerProduct(&velocity, &forward);
        if (push > 0) {
            if (dot > 0.5F) {
                float impulse = speed * (1 - dot);
                player->impulse_angle = game_angle(-velocity.x, -velocity.z);
                player->impulse_speed = impulse;
                player->impulse_decay =
                    impulse / (GAME_TICKS_PER_SECOND * 0.5F);
                player->speed = speed * dot;
            } else if (dot < -0.5F) {
                float impulse = speed * (dot + 1);
                player->impulse_angle = game_angle(-velocity.x, -velocity.z);
                player->impulse_speed = impulse;
                player->impulse_decay =
                    impulse / (GAME_TICKS_PER_SECOND * 0.5F);
                player->speed = speed * dot;
            } else {
                player->impulse_angle = game_angle(-velocity.x, -velocity.z);
                player->impulse_speed = speed;
                player->impulse_decay = speed / GAME_TICKS_PER_SECOND;
                player->speed = 0;
                player->resume_action_override = RESUME_LAND_BRAKE;
            }
        } else {
            player->impulse_angle = 0;
            player->impulse_speed = 0;
            player->impulse_decay = 0;
        }
    }
    player->push.x = 0;
    player->push.y = 0;
    player->push.z = 0;
}
