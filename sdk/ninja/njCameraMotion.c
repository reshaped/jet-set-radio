#include <ninja.h>
#include <sg_xpt.h>

typedef struct {
    Uint32 keyframe;
    Angle key;
} NJS_MKEY_A1;

typedef struct {
    void *p[5];
    Uint32 nb[5];
} NJS_MDATA5;

#define NJD_MTYPE_RGB_8 0x200
#define NJD_MTYPE_INTENSITY_9 0x400
#define NJD_MTYPE_SPOT_10 0x800
#define NJD_MTYPE_POINT_10 0x1000

/* leave in lower the index of the last key at or before frame. lower is 0
 * where every key is after frame. the caller starts lower at 0 and upper at the
 * key count. the keys must be in the order of their keyframes */
#define FIND_KEY(keys, frame, lower, upper, middle)                            \
    while ((upper) - (lower) > 1) {                                            \
        (middle) = ((lower) + (upper)) >> 1;                                   \
        if ((frame) >= (keys)[middle].keyframe) {                              \
            (lower) = (middle);                                                \
        } else {                                                               \
            (upper) = (middle);                                                \
        }                                                                      \
    }

#define START_CAMERA_MOTION(camera, motion, start_frame)                       \
    {                                                                          \
        motion_type = (motion)->type;                                          \
        factor_count = (motion)->inp_fn & ~NJD_MTYPE_MASK;                     \
        interpolation = ((motion)->inp_fn & NJD_MTYPE_MASK) > 0;               \
        _nj_cmotion_data_info_.mdata = (motion)->mdata;                        \
        _nj_cmotion_data_info_.nbFrame = (motion)->nbFrame;                    \
        _nj_cmotion_data_info_.frame = (start_frame);                          \
        _nj_cmotion_data_info_.factor = 0;                                     \
        _nj_cmotion_data_info_.m = 0;                                          \
        _nj_motion_camera_ = *(camera);                                        \
        _nj_cmotion_int_f_func_ =                                              \
            _nj_cmotion_int_f_func_table_[interpolation];                      \
        _nj_cmotion_int_l_func_ = _nj_cmotion_int_f_func_table_[0];            \
        _nj_cmotion_int_a_func_ = _nj_cmotion_int_a_func_table_[0];            \
    }

#define CAMERA_ENTRY_CASE(n, mdata)                                            \
    case n: {                                                                  \
        NJS_MDATA##n *entry = (mdata);                                         \
        _nj_cmotion_data_info_.p = entry->p;                                   \
        _nj_cmotion_data_info_.nb = entry->nb;                                 \
    } break

extern NJS_CAMERA _nj_motion_camera_;
extern struct nj_motion_info _nj_cmotion_data_info_;
typedef void (*vector_sampler)(NJS_MKEY_F *, Uint32, Uint32, Float *);
typedef void (*angle_sampler)(NJS_MKEY_A1 *, Uint32, Uint32, Angle *);
extern vector_sampler _nj_cmotion_int_f_func_;
extern vector_sampler _nj_cmotion_int_l_func_;
extern angle_sampler _nj_cmotion_int_a_func_;

/* a sampler interpolates from keys[index] toward the key after it, at the
 * frame in _nj_cmotion_data_info_. the key after the last of the nb keys is the
 * first. where the next key's keyframe is not after the key's, the two count
 * as 1 frame apart */
static void linear_angle(NJS_MKEY_A1 *keys, Uint32 index, Uint32 nb, Angle *out)
{
    Float span[2] = {1.0F, 1.0F};
    NJS_MKEY_A1 *key = &keys[index];
    NJS_MKEY_A1 *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    span[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_cmotion_data_info_.frame - (Float)key->keyframe) /
        span[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    *out = (Angle)(((Float)key->key * s) + ((Float)next->key * t));
}

static void linear_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 nb, Float *out)
{
    Float span[2] = {1.0F, 1.0F};
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    Float t;
    Float s;

    span[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_cmotion_data_info_.frame - (Float)key->keyframe) /
        span[(Sint32)(next->keyframe - key->keyframe) > 0];
    s = 1.0F - t;
    out[0] = (key->key[0] * s) + (next->key[0] * t);
    out[1] = (key->key[1] * s) + (next->key[1] * t);
    out[2] = (key->key[2] * s) + (next->key[2] * t);
}

static void overhauser_vector(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                              Float *out)
{
    Float span[2] = {1.0F, 1.0F};
    NJS_MKEY_F *before = &keys[(index + nb - 1) % nb];
    NJS_MKEY_F *key = &keys[index];
    NJS_MKEY_F *next = &keys[(index + 1) % nb];
    NJS_MKEY_F *after = &keys[(index + 2) % nb];
    Float t;
    Float square;
    Float cube;
    Float w0;
    Float w1;
    Float w2;
    Float w3;

    span[1] = (Float)(next->keyframe - key->keyframe);
    t = (_nj_cmotion_data_info_.frame - (Float)key->keyframe) /
        span[(Sint32)(next->keyframe - key->keyframe) > 0];
    square = t * t;
    cube = square * t;
    w0 = ((2.0F * square) - t - cube) * 0.5F;
    w1 = (1.5F * cube) - (2.5F * square) + 1.0F;
    w2 = (0.5F * t) - (1.5F * cube) + (2.0F * square);
    w3 = (cube - square) * 0.5F;
    out[0] = (w0 * before->key[0]) + (w1 * key->key[0]) + (w2 * next->key[0]) +
             (w3 * after->key[0]);
    out[1] = (w0 * before->key[1]) + (w1 * key->key[1]) + (w2 * next->key[1]) +
             (w3 * after->key[1]);
    out[2] = (w0 * before->key[2]) + (w1 * key->key[2]) + (w2 * next->key[2]) +
             (w3 * after->key[2]);
}

vector_sampler _nj_cmotion_int_f_func_table_[] = {linear_vector,
                                                  overhauser_vector};
angle_sampler _nj_cmotion_int_a_func_table_[] = {linear_angle};

static void position_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_F *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;

    register Uint32 upper;
    register Uint32 middle;
    Float value[3];

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_f_func_(keys, lower, nb, value);
        _nj_motion_camera_.px = value[0];
        _nj_motion_camera_.py = value[1];
        _nj_motion_camera_.pz = value[2];
    }
    _nj_cmotion_data_info_.factor++;
}

static void vector_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_F *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;

        if (0) {
            if (upper) {
            }
        }
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_l_func_(keys, lower, nb, value);
        value[0] += _nj_motion_camera_.px;
        value[1] += _nj_motion_camera_.py;
        value[2] += _nj_motion_camera_.pz;
        njPointCameraInterest(&_nj_motion_camera_, value[0], value[1],
                              value[2]);
    }
    _nj_cmotion_data_info_.factor++;
}

static void target_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_F *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Float value[3];

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_l_func_(keys, lower, nb, value);
        njPointCameraInterest(&_nj_motion_camera_, value[0], value[1],
                              value[2]);
    }
    _nj_cmotion_data_info_.factor++;
}

static void roll_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_A1 *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value;

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_a_func_(keys, lower, nb, &value);
        _nj_motion_camera_.roll = 0;
        njRollCameraInterest(&_nj_motion_camera_, value);
    }
    _nj_cmotion_data_info_.factor++;
}

static void angle_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_A1 *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value;

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_a_func_(keys, lower, nb, &value);
        njSetCameraAngle(&_nj_motion_camera_, value);
    }
    _nj_cmotion_data_info_.factor++;
}

/* run the channel of each factor that type names, in the order the record
 * holds them. NJD_MTYPE_TARGET_3 and NJD_MTYPE_VEC_3 share one factor, and so
 * do NJD_MTYPE_SPOT_10 and NJD_MTYPE_POINT_10. a factor the camera has no use
 * for is stepped over. roll is the form's roll channel */
#define RUN_CHANNELS(type, roll)                                               \
    {                                                                          \
        if ((type) & NJD_MTYPE_POS_0) {                                        \
            position_channel();                                                \
        }                                                                      \
        if ((type) & NJD_MTYPE_ANG_1) {                                        \
            _nj_cmotion_data_info_.factor++;                                   \
        }                                                                      \
        if ((type) & NJD_MTYPE_SCL_2) {                                        \
            _nj_cmotion_data_info_.factor++;                                   \
        }                                                                      \
        if ((type) & NJD_MTYPE_TARGET_3) {                                     \
            target_channel();                                                  \
        } else if ((type) & NJD_MTYPE_VEC_3) {                                 \
            vector_channel();                                                  \
        }                                                                      \
        if ((type) & NJD_MTYPE_ROLL_6) {                                       \
            roll();                                                            \
        }                                                                      \
        if ((type) & NJD_MTYPE_ANGLE_7) {                                      \
            angle_channel();                                                   \
        }                                                                      \
        if ((type) & NJD_MTYPE_RGB_8) {                                        \
            _nj_cmotion_data_info_.factor++;                                   \
        }                                                                      \
        if ((type) & NJD_MTYPE_INTENSITY_9) {                                  \
            _nj_cmotion_data_info_.factor++;                                   \
        }                                                                      \
        if ((type) & NJD_MTYPE_SPOT_10) {                                      \
            _nj_cmotion_data_info_.factor++;                                   \
        } else if ((type) & NJD_MTYPE_POINT_10) {                              \
            _nj_cmotion_data_info_.factor++;                                   \
        }                                                                      \
    }

void njCameraAction(NJS_CACTION *caction, Float frame)
{
    NJS_CAMERA *camera = caction->camera;
    NJS_MOTION *motion = caction->motion;
    Uint16 factor_count;
    Uint16 interpolation;
    Uint16 motion_type;

    if (!motion) {
        return;
    }
    if (frame >= (Float)motion->nbFrame) {
        return;
    }
    START_CAMERA_MOTION(camera, motion, frame);
    switch (factor_count) {
        CAMERA_ENTRY_CASE(1, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(2, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(3, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(4, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(5, _nj_cmotion_data_info_.mdata);
    default:
        return;
    }
    RUN_CHANNELS(motion_type, roll_channel);
    njSetCamera(&_nj_motion_camera_);
}

void njCameraMotion(NJS_CAMERA *camera, NJS_MOTION *motion, Float frame)
{
    Uint16 factor_count;
    Uint16 interpolation;
    Uint16 motion_type;

    if (!motion) {
        return;
    }
    if (frame >= (Float)motion->nbFrame) {
        return;
    }
    START_CAMERA_MOTION(camera, motion, frame);
    switch (factor_count) {
        CAMERA_ENTRY_CASE(1, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(2, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(3, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(4, _nj_cmotion_data_info_.mdata);
    default:
        return;
    }
    RUN_CHANNELS(motion_type, roll_channel);
    njSetCamera(&_nj_motion_camera_);
}

/* roll_channel for the Old forms, which roll the camera from its own roll and
 * not from 0 */
static void old_roll_channel(void)
{
    Uint32 factor = _nj_cmotion_data_info_.factor;
    NJS_MKEY_A1 *keys = _nj_cmotion_data_info_.p[factor];
    Uint32 nb;
    Uint32 frame;
    Uint32 lower;
    Uint32 upper;
    Uint32 middle;
    Angle value;

    if (keys) {
        nb = _nj_cmotion_data_info_.nb[factor];
        lower = 0;
        upper = nb;
        frame = (Uint32)_nj_cmotion_data_info_.frame;
        FIND_KEY(keys, frame, lower, upper, middle);
        _nj_cmotion_int_a_func_(keys, lower, nb, &value);
        njRollCameraInterest(&_nj_motion_camera_, value);
    }
    _nj_cmotion_data_info_.factor++;
}

void njCameraActionOld(NJS_CACTION *caction, Float frame)
{
    NJS_CAMERA *camera = caction->camera;
    NJS_MOTION *motion = caction->motion;
    Uint16 factor_count;
    Uint16 interpolation;
    Uint16 motion_type;

    if (!motion) {
        return;
    }
    if (frame >= (Float)motion->nbFrame) {
        return;
    }
    START_CAMERA_MOTION(camera, motion, frame);
    switch (factor_count) {
        CAMERA_ENTRY_CASE(1, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(2, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(3, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(4, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(5, _nj_cmotion_data_info_.mdata);
    default:
        return;
    }
    RUN_CHANNELS(motion_type, old_roll_channel);
    njSetCamera(&_nj_motion_camera_);
}

void njCameraMotionOld(NJS_CAMERA *camera, NJS_MOTION *motion, Float frame)
{
    Uint16 factor_count;
    Uint16 interpolation;
    Uint16 motion_type;

    if (!motion) {
        return;
    }
    if (frame >= (Float)motion->nbFrame) {
        return;
    }
    START_CAMERA_MOTION(camera, motion, frame);
    switch (factor_count) {
        CAMERA_ENTRY_CASE(1, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(2, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(3, _nj_cmotion_data_info_.mdata);
        CAMERA_ENTRY_CASE(4, _nj_cmotion_data_info_.mdata);
    default:
        return;
    }
    RUN_CHANNELS(motion_type, old_roll_channel);
    njSetCamera(&_nj_motion_camera_);
}
