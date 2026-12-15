#ifndef JGR_MOTION_ALLOCATE_H
#define JGR_MOTION_ALLOCATE_H

#include "motion/pose.h"

/* add to *count the nodes of model, its siblings and all their descendants,
 * whatever their flags */
void count_joints(Model *model, unsigned *count);
/* a motion with a track for each of model's joints, in source's rotation
 * format. its tracks have no channel set, and room for frames keys each. frames
 * must be 1 to 65535. the keys take room for all of frames, but Motion.frames
 * keeps only its low 16 bits. allocate_motion returns 0 where syMalloc fails,
 * and for a source index of 128 or more. the port also returns 0 for a null
 * source or an index with no format. it returns 0 too for a frames outside 1 to
 * 65535, or a size an unsigned can't hold */
Motion *allocate_motion(Model *model, Motion *source, unsigned frames);
/* a syMalloc copy of motion, which must be a one-frame motion that
 * allocate_motion made for model. the copy's header becomes a PoseHeader. its
 * format takes the low byte of motion->index, and its count model's joint
 * count, at most 255. the caller frees it with syFree. the original returns 0
 * only for an index of 128 or more, and doesn't check syMalloc. the port also
 * returns 0 where syMalloc fails, or for a model of 0 or over 255 joints. it
 * returns 0 too for a motion not laid out as allocate_motion lays out one frame
 */
PoseHeader *copy_motion_pose(Model *model, Motion *motion);

#endif
