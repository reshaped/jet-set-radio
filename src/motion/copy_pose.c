#include "ninja_memory.h"
#include "motion/allocate.h"
#include "motion/sampling.h"
#include "task/pool.h"

/* the most joints PoseHeader.count holds */
#define POSE_JOINTS_MAX 255

PoseHeader *copy_motion_pose(Model *model, Motion *motion)
{
    unsigned count = 0;
    int format;
    unsigned size;
    PoseHeader *pose;
    count_joints(model, &count);
#ifdef NONMATCHING
    format = motion_frame_format(motion, 0);
    if (format < 0 || !count || count > POSE_JOINTS_MAX ||
        motion->frames != 1 || motion->tracks != (MotionTrack *)(motion + 1) ||
        motion->tracks->positions != (Vec3 *)(motion->tracks + count)) {
        return 0;
    }
    /* each joint takes a track, a position, a scale and a rotation.
     * allocate_motion pads the rotation to a multiple of 4 bytes */
    size = sizeof(PoseHeader) + count * (sizeof(PoseTrack) + 2 * sizeof(Vec3));
    if (format == MOTION_SHORT) {
        size += count * (sizeof(ShortAngles) + sizeof(short));
    } else if (format == MOTION_ANGLES) {
        size += count * sizeof(Angles);
    } else {
        size += count * sizeof(Quaternion);
    }
#else
    if (motion->index >= MOTION_INDEX_LIMIT) {
        return 0;
    }
    format = motion_formats[motion->index];
    /* a joint takes 3 * 16 = 48 bytes under MOTION_SHORT. it takes 52 under
     * MOTION_ANGLES, and 7 * 8 = 56 otherwise. these are the port's arm's sums
     * with 4-byte pointers */
    size = sizeof(PoseHeader);
    if (format == MOTION_SHORT) {
        size += ((count << 1) + (unsigned)count) * 16;
    } else if (format == MOTION_ANGLES) {
        size += count * 52;
    } else {
        size += (((count << 2) << 1) - count) * 8;
    }
#endif
    pose = syMalloc(size);
#ifdef NONMATCHING
    if (!pose) {
        return 0;
    }
#endif
    njMemCopy4(pose, motion, size / 4);
    pose->format = motion->index;
    pose->count = count;
    return pose;
}
