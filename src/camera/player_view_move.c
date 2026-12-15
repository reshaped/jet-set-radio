#include "camera/view_commands.h"

#pragma opt_propagation off

#define SHIFT_COMPONENT(point, axis)                                           \
    do {                                                                       \
        const float *delta = &player->position_delta.axis;                     \
        view->point.axis += *delta;                                            \
    } while (0)

#define SHIFT_POINT(point)                                                     \
    do {                                                                       \
        SHIFT_COMPONENT(point, x);                                             \
        SHIFT_COMPONENT(point, y);                                             \
        SHIFT_COMPONENT(point, z);                                             \
    } while (0)

void move_player_view(PlayerView *view, Player *player)
{
    view->position.x += player->position_delta.x;
    view->position.y += player->position_delta.y;
    view->position.z += player->position_delta.z;
    SHIFT_POINT(desired_position);
    SHIFT_POINT(target);
    SHIFT_POINT(desired_target);
}
