#include "motion/angles.h"
#include "motion/math.h"
#include "object/route_marker.h"
#include "player/player.h"

/* the arrow's tilt at its fixed place, in 1/65536 turns: 20 degrees */
#define FIXED_TILT 0xe38
/* the most the arrow turns toward the marker in a tick */
#define TURN_STEP 0x400
/* how far the arrow slides in a tick, as a share of the way out */
#define SLIDE_STEP 0.025F
/* at its fixed place the arrow's offset is ARROW_SETBACK along -z. at full
 * reach it also moves out by REACH_SHARE of the marker's distance */
#define ARROW_SETBACK 2
#define REACH_SHARE 0.04F

/* how far out the arrow sits, from 0 at its fixed place to 1 at full
 * reach */
static float arrow_reach;

void position_route_marker(RouteMarkerTask *marker)
{
    float dx, dz, sine, cosine;
    Player *player = (Player *)find_task(TASK_PLAYER);

    switch (marker->transition) {
    case MARKER_TRACKING:
    case MARKER_RETRACT:
    case MARKER_EXTEND:
        marker->desired_rotation.x = 0;
        marker->desired_rotation.y = route_marker_angle(marker);
        dx = marker->position.x - player->position.x;
        dz = marker->position.z - player->position.z;
        marker->distance = game_sqrt(dx * dx + dz * dz);
        sine = njSin(marker->desired_rotation.y);
        cosine = njCos(marker->desired_rotation.y);
        marker->offset.x = sine * marker->distance * arrow_reach * REACH_SHARE;
        marker->offset.y = 0;
        marker->offset.z =
            -cosine * marker->distance * arrow_reach * REACH_SHARE -
            ARROW_SETBACK;
        switch (marker->transition) {
        case MARKER_RETRACT:
            if (arrow_reach > 0) {
                arrow_reach -= SLIDE_STEP;
            } else if (arrow_reach <= 0) {
                marker->transition = MARKER_FIXED;
            }
            break;
        case MARKER_EXTEND:
            if (arrow_reach < 1) {
                arrow_reach += SLIDE_STEP;
            } else if (arrow_reach >= 1) {
                marker->transition = MARKER_TRACKING;
            }
            break;
        case MARKER_TRACKING:
            arrow_reach = 1;
            marker->desired_rotation.x = ANGLE_QUARTER_TURN;
            break;
        }
        break;
    default:
        arrow_reach = 0;
        marker->desired_rotation.x = FIXED_TILT;
        marker->desired_rotation.y = route_marker_angle(marker);
        marker->offset.x = 0;
        marker->offset.y = 0;
        marker->offset.z = -ARROW_SETBACK;
        break;
    }
}

void turn_route_marker(RouteMarkerTask *marker)
{
    marker->rotation.y =
        step_angle(marker->rotation.y, marker->desired_rotation.y, TURN_STEP);
    marker->rotation.x = marker->desired_rotation.x;
}
