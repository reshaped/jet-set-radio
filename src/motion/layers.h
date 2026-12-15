#ifndef JGR_MOTION_LAYERS_H
#define JGR_MOTION_LAYERS_H

#include "motion/motion.h"

typedef void (*LayerRenderer)(Model *, MotionState *, MotionState *);
/* @bug the quaternion format's walker is draw_angle_layers, which reads no
 * quaternion keys */
extern LayerRenderer layer_renderers[MOTION_FORMAT_COUNT];

/* draw model posed by base at base_frame, with overlay at overlay_frame laid
 * over it. mode, a MeshMode, picks each joint's mesh draw. base's rotation
 * format picks the walker for both motions. it returns 1. the port returns 0
 * for a mode out of range, and for a motion or frame it can't sample */
int draw_layered_motion(Model *model, Motion *base, float base_frame,
                        Motion *overlay, float overlay_frame, int mode);
/* each draws model's joints in preorder. base->track and overlay->track each
 * step past one track at every joint */
void draw_angle_layers(Model *model, MotionState *base, MotionState *overlay);
void draw_short_layers(Model *model, MotionState *base, MotionState *overlay);
/* each applies one channel of a joint to the current matrix. the keys are
 * overlay's where its track has the channel, and base's where only base's
 * does. with the channel in neither track, the bind transform applies */
void layer_position(Model *model, MotionState *base, MotionState *overlay);
void layer_rotation(Model *model, MotionState *base, MotionState *overlay);
void layer_scale(Model *model, MotionState *base, MotionState *overlay);
void layer_short_rotation(Model *model, MotionState *base,
                          MotionState *overlay);

#endif
