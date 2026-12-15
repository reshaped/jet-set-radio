#include "player/player_contact_motion.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "player/player.h"
#include "collision/contact.h"

int player_slope_angle(int angle, SegmentHit *hit)
{
    Line line;
    Vec3 point;

    line.origin.x = hit->point.x - njSin(angle);
    line.origin.y = hit->point.y;
    line.origin.z = hit->point.z - njCos(angle);
    line.direction.x = 0;
    line.direction.y = 1;
    line.direction.z = 0;
    if (njDistanceL2PL(&line, &hit->plane, &point) != 0) {
        return ANGLE_QUARTER_TURN;
    }
    return game_angle(point.y - hit->point.y,
                      horizontal_distance(&hit->point, &point));
}
