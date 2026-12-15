#ifndef JGR_STAGE1_TRACK_H
#define JGR_STAGE1_TRACK_H

/* KEY_MOTION gives the track prop its placement's KeyMotion, data.track.
 * the skater's hit from any direction starts the track while
 * HIT_MOTION_IDLE. the hit sets the prop's yaw from the skater's velocity,
 * and the track plays once */
#define KEY_MOTION
#define PROP(name) name##_stage1_track
#define TWO_WAY 0
#define GROUP_COLLISION 0
#include "stages/directional_prop.h"

#endif
