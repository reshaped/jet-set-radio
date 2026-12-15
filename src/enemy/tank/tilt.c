#include "enemy/tank/tank.h"
#include "motion/bake.h"

void pose_tank_barrel(Tank *tank)
{
    float overlay_frame;
    Motion *layer;

    if (tank->barrel_yaw < 0) {
        layer = tank_motions[TANK_CLIP_BARREL_NEGATIVE];
        overlay_frame = tank->barrel_yaw / -(float)TANK_AIM_LIMIT;
    } else {
        layer = tank_motions[TANK_CLIP_BARREL_POSITIVE];
        overlay_frame = tank->barrel_yaw / (float)TANK_AIM_LIMIT;
    }
    if (overlay_frame > 1) {
        overlay_frame = 1;
    }
    bake_layers(tank->model, tank->pose, 0, tank->pose, 0, layer,
                overlay_frame);
}
