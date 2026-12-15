#ifndef JGR_EXPAND_H
#define JGR_EXPAND_H

#include "motion/keyframes.h"

typedef struct {
    unsigned frame;
    Quaternion value;
} QuaternionKey;

typedef struct {
    VectorKey *positions;
    QuaternionKey *rotations;
    unsigned position_count, rotation_count;
} QuaternionTrack;

typedef struct {
    VectorKey *positions;
    QuaternionKey *rotations;
    VectorKey *scales;
    unsigned position_count, rotation_count, scale_count;
} QuaternionScaleTrack;

#ifdef NONMATCHING
#define MOTION_FRAME_LIMIT 65535

/* the port refuses a source without tracks or frames. it refuses more frames
 * than Motion.frames holds. it refuses a count whose dense size could overflow
 * an unsigned */
static inline int can_expand_motion(const KeyMotion *source, unsigned count)
{
    unsigned stride;
    if (!source || !source->tracks || !source->frames ||
        source->frames > MOTION_FRAME_LIMIT) {
        return 0;
    }
    /* each track's most bytes: its MotionTrack, and a position, a quaternion
     * and a scale for every frame */
    stride = sizeof(MotionTrack) +
             (2 * sizeof(Vec3) + sizeof(Quaternion)) * source->frames;
    return count <= (~0U - sizeof(Motion)) / stride;
}

/* channel names a field prefix of the sparse track. the caller's key cursor on
 * that channel must have the same name. CHANNEL_KEYS is the sparse track's
 * first key on the channel, or null for none. NEXT_KEY_AT is whether the key
 * after the cursor starts at time. the port takes a channel as keyed where its
 * count is nonzero. the size loop does so in every build. the port's
 * NEXT_KEY_AT reads no key past the channel's last */
#define CHANNEL_KEYS(sparse, channel)                                          \
    ((sparse)->channel##_count ? (sparse)->channel##s : 0)
#define NEXT_KEY_AT(sparse, channel, time)                                     \
    ((channel) + 1 < (sparse)->channel##s + (sparse)->channel##_count &&       \
     (time) == (channel)[1].frame)
#define SCALE_VALUE(position, scale) ((scale)->value)
#else
/* the original takes a channel as keyed where its pointer is nonnull. it reads
 * the frame of the key after the channel's last */
#define CHANNEL_KEYS(sparse, channel) ((sparse)->channel##s)
#define NEXT_KEY_AT(sparse, channel, time) ((time) == (channel)[1].frame)
/* @bug the original fills every scale frame from the position key that the
 * position loop ended on, never from a scale key. a track without position
 * keys copies from a null one */
#define SCALE_VALUE(position, scale) ((position)->value)
#endif

typedef Motion *(*TrackExpander)(KeyMotion *, unsigned);
/* each makes a dense Motion from the first count tracks of source. the tracks'
 * layout is the expander's: PositionTrack for expand_positions, RotationTrack
 * for expand_rotations, and ScaleTrack for expand_scales. QuaternionTrack
 * serves expand_quaternions, and QuaternionScaleTrack expand_quaternion_scales.
 * the Motion, its tracks and its keys share one syMalloc block. each returns
 * null where the allocation fails. the port returns null too where
 * can_expand_motion refuses.
 *
 * a channel CHANNEL_KEYS finds gets a key for every frame, and its bit in the
 * track. each sparse key holds until the next one's frame */
/* @bug in the original, expand_quaternions' positions and the scales of
 * expand_scales and expand_quaternion_scales don't hold each sparse key until
 * the next one's frame */
Motion *expand_positions(KeyMotion *source, unsigned count);
Motion *expand_rotations(KeyMotion *source, unsigned count);
Motion *expand_scales(KeyMotion *source, unsigned count);
Motion *expand_quaternions(KeyMotion *source, unsigned count);
Motion *expand_quaternion_scales(KeyMotion *source, unsigned count);

#define TRACK_EXPANDER_COUNT 5
/* the expanders, in the order declared above */
extern TrackExpander track_expanders[TRACK_EXPANDER_COUNT];

#endif
