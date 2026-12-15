#ifndef JGR_EFFECT_CAMERA_H
#define JGR_EFFECT_CAMERA_H

#include "motion/motion.h"

typedef struct {
    Camera *camera;
    KeyMotion *motion;
} EffectCamera;

/* the effect map is the stage's, from set_effect_map. update_effect_setting
 * sets effect_setting from the first of its volumes that holds camera_position,
 * or to 0. the tick calls reset_camera_position before its tasks update, so
 * a camera has to set camera_position again each tick. init_effect_map
 * clears the map, the setting and the position */
void init_effect_map(void);
void reset_camera_position(void);
void update_effect_setting(void);

/* the authored camera clips of graffiti shots, by Player.effect_camera. the
 * table lies in PLAYER.AFS member 16 */
extern EffectCamera **effect_cameras;

#endif
