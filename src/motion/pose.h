#ifndef JGR_POSE_H
#define JGR_POSE_H

#include "motion/motion.h"

/* a pose: copy_motion_pose's byte copy of a one-frame Motion and the block it
 * heads. a PoseHeader lies over the Motion. a PoseTrack lies over each of its
 * count tracks, one a joint in preorder. each joint's position, rotation and
 * scale follow them, whether or not its track has the channel. format holds the
 * Motion's index. the copied pointers point into the source Motion's block, and
 * draw_pose reads none of them */
typedef struct {
    unsigned channels;
    void *source_keys[3];
} PoseTrack;

typedef struct {
    unsigned char format, count;
    unsigned short source_frames;
    MotionTrack *source_tracks;
} PoseHeader;

/* the bytes a ShortAngles rotation takes in a pose: six, and two of padding */
enum { POSE_SHORT_ROTATION_BYTES = 8 };

/* draw model in pose, each joint's mesh by mode, a MeshMode. pose must have a
 * joint for each of model's. it returns 1. the port returns 0 for a null pose,
 * a mode out of range, or a format that motion_formats maps to
 * MOTION_NO_FORMAT */
int draw_pose(Model *model, PoseHeader *pose, int mode);

#endif
