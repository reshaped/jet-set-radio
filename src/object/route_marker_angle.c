#include "motion/vector.h"
#include "motion/angles.h"
#include "object/route_marker.h"
#include "player/player.h"

int route_marker_angle(RouteMarkerTask *marker)
{
    Vec3 target, direction, cross;
    int angle;
    float x, z;
    Player *player = (Player *)find_task(TASK_PLAYER);
    PlayerView *view = (PlayerView *)find_task(TASK_CAMERA);

    if (!player || !view) {
        return 0;
    }
    x = player->position.x;
    z = player->position.z;
    target.x = marker->position.x - x;
    target.y = 0;
    target.z = marker->position.z - z;
    direction.x = view->current.direction.x;
    direction.y = 0;
    direction.z = view->current.direction.z;
    if (target.x == 0 && target.z == 0) {
        return 0;
    }

    angle = angle_between_vectors(&target, &direction);
    njOuterProduct(&target, &direction, &cross);
    if (cross.y < 0) {
        angle = ANGLE_FULL_TURN - angle;
    }
    return angle;
}
