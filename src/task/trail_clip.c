#include "task/trail.h"

/* the bounds of view, each excluded: the depths and the screen */
#define NEAR_Z 1
#define FAR_Z 500
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

int trail_clipped(Vec3 *points, SpritePoint *screen)
{
    if (points[0].z <= NEAR_Z || points[0].z >= FAR_Z) {
        return 1;
    }
    if (points[1].z <= NEAR_Z || points[1].z >= FAR_Z) {
        return 1;
    }
    if (screen[0].x < 0 || screen[0].x >= SCREEN_WIDTH) {
        return 1;
    }
    if (screen[1].x < 0 || screen[1].x >= SCREEN_WIDTH) {
        return 1;
    }
    if (screen[0].y < 0 || screen[0].y >= SCREEN_HEIGHT) {
        return 1;
    }
    if (screen[1].y < 0 || screen[1].y >= SCREEN_HEIGHT) {
        return 1;
    }
    return 0;
}
