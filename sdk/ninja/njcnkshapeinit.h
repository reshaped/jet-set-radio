/* INIT_SHAPE, and the steps that DRAW_SHAPE uses. INIT_SHAPE sets the layout of
 * a vertex chunk for the shape draws. a chunk's first word holds its type in
 * its low half. its second word holds its vertex count in its high half. vertex
 * i's position starts at word _nj_cnk_shape_v_ini_ + i *
 * _nj_cnk_shape_nextstep_ of the chunk. its normal and color start likewise at
 * _nj_cnk_shape_n_ini_ and _nj_cnk_shape_c_ini_. a position or a normal takes
 * three words, and a D8 color one. each of the three offsets is NO_FIELD where
 * the layout has no such field */
#include "ninja/njcnkshape.h"

#define NJD_CV 34
#define NJD_CV_D8 35
#define NJD_CV_VN 41
#define NJD_CV_VN_D8 42
#define NJD_CE 255
#define SHAPE_COLOR 0x4000

void INIT_SHAPE(Int type)
{
    switch (type) {
    case NJD_CV:
        _nj_cnk_shape_nextstep_ = 3;
        _nj_cnk_shape_v_ini_ = CHUNK_HEADER_WORDS;
        _nj_cnk_shape_n_ini_ = NO_FIELD;
        _nj_cnk_shape_c_ini_ = NO_FIELD;
        _nj_mot_shape_data_type_ &= ~(SHAPE_COLOR | NJD_MTYPE_NORM_5);
        break;
    case NJD_CV_D8:
        _nj_cnk_shape_nextstep_ = 4;
        _nj_cnk_shape_v_ini_ = CHUNK_HEADER_WORDS;
        _nj_cnk_shape_n_ini_ = NO_FIELD;
        _nj_cnk_shape_c_ini_ = 5;
        _nj_mot_shape_data_type_ &= ~NJD_MTYPE_NORM_5;
        break;
    case NJD_CV_VN:
        _nj_cnk_shape_nextstep_ = 6;
        _nj_cnk_shape_v_ini_ = CHUNK_HEADER_WORDS;
        _nj_cnk_shape_n_ini_ = 5;
        _nj_cnk_shape_c_ini_ = NO_FIELD;
        _nj_mot_shape_data_type_ &= ~SHAPE_COLOR;
        break;
#ifdef SIMPLE_SHAPE
    case NJD_CV_VN_D8:
        _nj_cnk_shape_nextstep_ = 7;
        _nj_cnk_shape_v_ini_ = CHUNK_HEADER_WORDS;
        _nj_cnk_shape_n_ini_ = 5;
        _nj_cnk_shape_c_ini_ = 8;
        break;
#endif
    default:
        _nj_cnk_shape_nextstep_ = 0;
        _nj_cnk_shape_v_ini_ = NO_FIELD;
        _nj_cnk_shape_n_ini_ = NO_FIELD;
        _nj_cnk_shape_c_ini_ = NO_FIELD;
        _nj_mot_shape_data_type_ = 0;
        break;
    }
}

/* the steps that fill a vertex of _nj_shape_buf_, which takes the chunk's
 * layout. a key holds each vertex's triple, packed */
#define COPY_POSITION()                                                        \
    vertex[0] = src[_nj_cnk_shape_v_ini_];                                     \
    vertex[1] = src[_nj_cnk_shape_v_ini_ + 1];                                 \
    vertex[2] = src[_nj_cnk_shape_v_ini_ + 2];                                 \
    vertex += _nj_cnk_shape_nextstep_

#define COPY_NORMAL()                                                          \
    normal[0] = src[_nj_cnk_shape_n_ini_];                                     \
    normal[1] = src[_nj_cnk_shape_n_ini_ + 1];                                 \
    normal[2] = src[_nj_cnk_shape_n_ini_ + 2];                                 \
    normal += _nj_cnk_shape_nextstep_

#define COPY_COLOR()                                                           \
    *color = src_color[_nj_cnk_shape_c_ini_];                                  \
    color += _nj_cnk_shape_nextstep_

#define BLEND_NORMAL()                                                         \
    j = i * 3;                                                                 \
    njCnkInterpolatesNormal((NJS_VECTOR *)&n0[j], (NJS_VECTOR *)&n1[j],        \
                            normal, normal_t);                                 \
    normal += _nj_cnk_shape_nextstep_

/* set lower to the last of the factor's nb keys whose keyframe the frame has
 * reached. the frame is cut to a whole one first. lower is 0 where the frame
 * has reached none. the keys must be sorted by keyframe */
#define FIND_SHAPE_KEY()                                                       \
    nb = _nj_shape_data_info_.nb[_nj_shape_data_info_.factor];                 \
    lower = 0;                                                                 \
    upper = nb;                                                                \
    frame = (Uint32)_nj_shape_data_info_.frame;                                \
    while (upper - lower > 1) {                                                \
        middle = (lower + upper) >> 1;                                         \
        if (frame >= keys[middle].keyframe) {                                  \
            lower = middle;                                                    \
        } else {                                                               \
            upper = middle;                                                    \
        }                                                                      \
    }
