#include <assert.h>
#include <string.h>
#include "motion/mix.h"

enum { JOINTS = 4, FRAMES = 4 };
/* the count of channel masks: every set of the five bits from
 * CHANNEL_POSITION to CHANNEL_SHORT_ANGLES */
#define MASKS 32
static Model tree[JOINTS];
static MotionTrack output[JOINTS], left[JOINTS], right[JOINTS];
static Vec3 positions[JOINTS][FRAMES], scales[JOINTS][FRAMES];
static Angles angles[JOINTS][FRAMES];
static ShortAngles shorts[JOINTS][FRAMES];
static MotionState first, second;
static MotionTrack *cursor;
static unsigned written[JOINTS];
static unsigned rotation;
static int frame;

static int check_call(Model *model, unsigned channel, MotionState *a,
                      MotionState *b, float weight)
{
    int i = (int)(model - tree);
    assert(i >= 0 && i < JOINTS && cursor == output + i);
    assert(a == &first && a->track == left + i);
    assert(b == &second && b->track == right + i);
    assert(weight == 0.625F);
    assert(((a->track->channels | b->track->channels) & channel) != 0);
    assert(!(written[i] & channel));
    written[i] |= channel;
    return i;
}

void mix_position(Model *model, Vec3 *out, Vec3 *a, MotionState *base, Vec3 *b,
                  MotionState *other, float weight)
{
    int i = check_call(model, CHANNEL_POSITION, base, other, weight);
    assert(a == left[i].positions && b == right[i].positions);
    assert(out == &positions[i][frame]);
    out->x = 41 + i;
}

void mix_rotation(Model *model, Angles *out, Angles *a, MotionState *base,
                  Angles *b, MotionState *other, float weight)
{
    int i = check_call(model, CHANNEL_ROTATION, base, other, weight);
    assert(rotation == CHANNEL_ROTATION);
    assert(a == left[i].rotations && b == right[i].rotations);
    assert(out == &angles[i][frame]);
    *out = (Angles){-2 - i, 65540, 0x12345};
}

void mix_short_rotation(Model *model, Angles *out, ShortAngles *a,
                        MotionState *base, ShortAngles *b, MotionState *other,
                        float weight)
{
    int i = check_call(model, CHANNEL_SHORT_ANGLES, base, other, weight);
    assert(rotation == CHANNEL_SHORT_ANGLES);
    assert(a == left[i].rotations && b == right[i].rotations);
    *out = (Angles){-2 - i, 65540, 0x12345};
}

void mix_scale(Model *model, Vec3 *out, Vec3 *a, MotionState *base, Vec3 *b,
               MotionState *other, float weight)
{
    int i = check_call(model, CHANNEL_SCALE, base, other, weight);
    assert(a == left[i].scales && b == right[i].scales);
    assert(out == &scales[i][frame]);
    out->z = 81 + i;
}

static void check_mix(MixWriter writer, unsigned format, unsigned a, unsigned b)
{
    int i, j;
    unsigned channels = CHANNEL_POSITION | format | CHANNEL_SCALE;
    static Vec3 vectors[JOINTS][4];
    static Angles wide[JOINTS][2];
    static ShortAngles narrow[JOINTS][2];

    rotation = format;
    memset(positions, 0, sizeof(positions));
    memset(angles, 0, sizeof(angles));
    memset(shorts, 0, sizeof(shorts));
    memset(scales, 0, sizeof(scales));
    memset(written, 0, sizeof(written));
    for (i = 0; i < JOINTS; ++i) {
        left[i].positions = &vectors[i][0];
        left[i].scales = &vectors[i][1];
        right[i].positions = &vectors[i][2];
        right[i].scales = &vectors[i][3];
        if (format == CHANNEL_SHORT_ANGLES) {
            left[i].rotations = &narrow[i][0];
            right[i].rotations = &narrow[i][1];
            output[i].rotations = shorts[i];
        } else {
            left[i].rotations = &wide[i][0];
            right[i].rotations = &wide[i][1];
            output[i].rotations = angles[i];
        }
        output[i].positions = positions[i];
        output[i].scales = scales[i];
        output[i].channels = i == 0 ? 0 : CHANNEL_QUATERNION | channels;
    }
    left[0].channels = a;
    right[0].channels = b;
    left[1].channels = 0;
    right[1].channels = 0;
    left[2].channels = CHANNEL_SCALE;
    right[2].channels = format;
    left[3].channels = format;
    right[3].channels = CHANNEL_POSITION;
    first.track = left;
    second.track = right;
    cursor = output;
    writer(0, &cursor, frame, &first, &second, 0.625F);
    assert(cursor == output && first.track == left && second.track == right);

    writer(tree, &cursor, frame, &first, &second, 0.625F);
    assert(cursor == output + JOINTS);
    assert(first.track == left + JOINTS && second.track == right + JOINTS);
    for (i = 0; i < JOINTS; ++i) {
        unsigned expected = (left[i].channels | right[i].channels) & channels;
        assert(output[i].positions == positions[i]);
        assert(output[i].scales == scales[i]);
        if (format == CHANNEL_SHORT_ANGLES) {
            assert(output[i].rotations == shorts[i]);
        } else {
            assert(output[i].rotations == angles[i]);
        }
        assert(written[i] == expected);
        assert(output[i].channels ==
               (i == 0 ? expected : CHANNEL_QUATERNION | expected));
        for (j = 0; j < FRAMES; ++j) {
            unsigned bits = j == frame ? expected : 0;
            int full = (bits & CHANNEL_ROTATION) != 0;
            int packed = (bits & CHANNEL_SHORT_ANGLES) != 0;
            assert(positions[i][j].x ==
                   ((bits & CHANNEL_POSITION) ? 41 + i : 0));
            assert(scales[i][j].z == ((bits & CHANNEL_SCALE) ? 81 + i : 0));
            assert(angles[i][j].x == (full ? -2 - i : 0));
            assert(angles[i][j].y == (full ? 65540 : 0));
            assert(angles[i][j].z == (full ? 0x12345 : 0));
            assert(shorts[i][j].x == (packed ? -2 - i : 0));
            assert(shorts[i][j].y == (packed ? 4 : 0));
            assert(shorts[i][j].z == (packed ? 0x2345 : 0));
        }
    }
}

static void check_writer(MixWriter writer, unsigned format)
{
    /* a writer sets or clears only the channel bits it can mix: position,
     * scale and its rotation format. the quaternion bit and the other
     * rotation format's bit stay as they were */
    for (frame = 0; frame < FRAMES; ++frame) {
        for (unsigned a = 0; a < MASKS; ++a) {
            for (unsigned b = 0; b < MASKS; ++b) {
                check_mix(writer, format, a, b);
            }
        }
    }
}

int main(void)
{
    tree[0].child = &tree[1];
    tree[1].sibling = &tree[2];
    tree[0].sibling = &tree[3];
    check_writer(write_angle_mix, CHANNEL_ROTATION);
    check_writer(write_short_mix, CHANNEL_SHORT_ANGLES);
    return 0;
}
