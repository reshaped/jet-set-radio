#ifndef JGR_LISTENER_H
#define JGR_LISTENER_H

#include "camera/view.h"

/* the effects task's listener, as update_effects copies it from
 * current_camera */
typedef struct {
    /* velocity is position's change since the last update, and speed its
     * length */
    Vec3 position, velocity;
    float speed;
    Vec3 direction;
    float horizontal; /* the length of direction in the XZ plane */
    int angle; /* direction's yaw, from 0 to ANGLE_FULL_TURN - 1 */
} Listener;

#endif
