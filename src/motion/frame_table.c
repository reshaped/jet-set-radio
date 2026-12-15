#include "motion/sampling.h"
#include "motion/discrete.h"
#include "motion/mesh.h"

FrameRenderer frame_renderers[MOTION_FORMAT_COUNT] = {
    draw_angle_frame, draw_quaternion_frame, draw_short_frame};

int draw_motion_frame(Model *model, Motion *motion, int frame, int mode)
{
#ifdef NONMATCHING
    int format = motion_frame_format(motion, frame);
    if (format < 0 || (unsigned)mode >= MESH_MODE_COUNT) {
        return 0;
    }
    if (!model) {
        return 1;
    }
#else
    int format = motion_formats[motion->index];
#endif
    MotionTrack *tracks = motion->tracks;
    begin_joint_draw(mode);
    frame_renderers[format](model, &tracks, frame, mode);
    end_joint_draw(mode);
    return 1;
}
