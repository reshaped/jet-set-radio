/* update_camera sets the event's shadow scale on every tick. destroy_camera
 * puts play's back */
#include "motion/shadow.h"
#include "camera/camera.h"

void destroy_camera(Task *task)
{
    set_shadow_projection_scale(PLAY_SHADOW_XZ, PLAY_SHADOW_Y, PLAY_SHADOW_XZ);
}
