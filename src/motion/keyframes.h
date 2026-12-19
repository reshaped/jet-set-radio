#ifndef JGR_MOTION_KEYFRAMES_H
#define JGR_MOTION_KEYFRAMES_H

#include "motion/motion.h"

/* the layouts of a sparse track, each named for the last of its channels. one
 * layout serves every track of a KeyMotion. KEY_TRACK_FORMATS maps its channel
 * mask to the layout of the highest channel */
enum {
    KEY_POSITION_TRACK,
    KEY_ROTATION_TRACK,
    KEY_SCALE_TRACK,
    KEY_TRACK_COUNT
};
#define KEY_CHANNEL_COUNT 8
/* the samplers, as KeyState.mode and as an index of each channel's sampler
 * table. KeyMotion.interpolation's KEY_INTERPOLATION_MASK bits hold the mode of
 * every channel. with KEY_UNSUPPORTED_INTERPOLATION set the original indexes
 * past the tables, and the port draws nothing */
enum { KEY_LINEAR, KEY_SPLINE, KEY_SAMPLER_COUNT };
#define KEY_INTERPOLATION_SHIFT 6
#define KEY_INTERPOLATION_MASK 0xc0
#define KEY_UNSUPPORTED_INTERPOLATION 0x80
#define KEY_TRACK_FORMATS                                                      \
    {KEY_POSITION_TRACK, KEY_POSITION_TRACK, KEY_ROTATION_TRACK,               \
     KEY_ROTATION_TRACK, KEY_SCALE_TRACK,    KEY_SCALE_TRACK,                  \
     KEY_SCALE_TRACK,    KEY_SCALE_TRACK}

typedef struct {
    unsigned frame;
    Vec3 value;
} VectorKey;

typedef struct {
    unsigned frame;
    Angles value;
} RotationKey;

typedef struct {
    VectorKey *positions;
    unsigned position_count;
} PositionTrack;

typedef struct {
    VectorKey *positions;
    RotationKey *rotations;
    unsigned position_count, rotation_count;
} RotationTrack;

typedef struct {
    VectorKey *positions;
    RotationKey *rotations;
    VectorKey *scales;
    unsigned position_count, rotation_count, scale_count;
} ScaleTrack;

/* where a walker stands in a KeyMotion. track is the current joint's, in the
 * motion's layout. first and second are the frames around the sample, and
 * weight is how far past first it lies. second is 0 where the sample wraps
 * to the motion's start. mode is the sampler, KEY_LINEAR or KEY_SPLINE */
typedef struct {
    void *track;
    unsigned first, second;
    float weight;
    int mode;
} KeyState;

#ifdef NONMATCHING
/* the index of the key that the port holds, or -1 to blend. it holds the first
 * key up to its frame, and the last key past its frame. the original reads
 * outside the keys in both places. a sample that wraps always blends */
static inline int held_key(unsigned first, unsigned last, unsigned count,
                           KeyState *state)
{
    if (state->second) {
        if (state->second <= first) {
            return 0;
        }
        if (state->second > last) {
            return count - 1;
        }
    }
    return -1;
}
#define HAS_KEYS(keys, count) ((keys) && (count))
#else
#define HAS_KEYS(keys, count) (keys)
#endif

#ifdef NONMATCHING
#if SHINE_SCENERY
/* Both key layouts begin with an unsigned frame. After held_key, the
 * sample falls between two entries in frame order. Find the first key
 * at or past the second frame, including the first of any duplicates. */
static inline unsigned key_frame(const char *keys, unsigned stride, unsigned i)
{
    return *(const unsigned *)(keys + i * stride);
}

static inline unsigned next_key_index(const void *keys, unsigned stride,
                                      unsigned count, unsigned frame)
{
    unsigned low = 0, high = count;
    /* Dense tracks have one key per frame. */
    if (frame < count && key_frame(keys, stride, frame) == frame &&
        (!frame || key_frame(keys, stride, frame - 1) < frame)) {
        return frame;
    }
    while (high - low > 4) {
        unsigned mid = low + (high - low) / 2;
        if (key_frame(keys, stride, mid) < frame) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    while (low < high && key_frame(keys, stride, low) < frame) {
        ++low;
    }
    return low;
}
#define SEEK_KEY(key, count, target)                                           \
    ((key) += next_key_index((key), sizeof *(key), (count), (target)))
#endif
#endif

#ifndef SEEK_KEY
#define SEEK_KEY(key, count, target)                                           \
    while ((key)->frame < (target)) {                                          \
        ++(key);                                                               \
    }
#endif

/* the value of a channel at state's sample, blended from the keys on either
 * side of it. key is the first of the channel's count keys. a sample that
 * wraps blends the last key into the first */
static inline void sample_vector(Vec3 *value, VectorKey *key, unsigned count,
                                 KeyState *state)
{
    VectorKey *previous;
#ifdef NONMATCHING
    int held = held_key(key->frame, key[count - 1].frame, count, state);
    if (held >= 0) {
        *value = key[held].value;
        return;
    }
#endif
    if (!state->second) {
        previous = &key[count - 1];
        interpolate_vector(value, &previous->value, &key->value, state->weight);
    } else {
        SEEK_KEY(key, count, state->second);
        previous = key - 1;
        interpolate_vector(value, &previous->value, &key->value,
                           (state->weight + state->first - previous->frame) /
                               (key->frame - previous->frame));
    }
}

static inline void sample_angles(Angles *value, RotationKey *key,
                                 unsigned count, KeyState *state)
{
    RotationKey *previous;
#ifdef NONMATCHING
    int held = held_key(key->frame, key[count - 1].frame, count, state);
    if (held >= 0) {
        *value = key[held].value;
        return;
    }
#endif
    if (!state->second) {
        previous = &key[count - 1];
        interpolate_angles(value, &previous->value, &key->value, state->weight);
    } else {
        SEEK_KEY(key, count, state->second);
        previous = key - 1;
        interpolate_angles(value, &previous->value, &key->value,
                           (state->weight + state->first - previous->frame) /
                               (key->frame - previous->frame));
    }
}

#endif
