/* DRAW_SHAPE, a shape motion's step for one node. njCnkShapeE.c builds it for
 * linear keys, and njCnkShapeS.c for linear and spline ones. it blends the
 * model's points, normals or both by the node's keys into _nj_shape_buf_. the
 * buffer takes the layout of the model's vertex chunk. it then draws the model
 * from there, and gives it back its own vlist. with SPLINE_SHAPE the points
 * blend through four keys, and the normals still through two */
#ifdef SPLINE_SHAPE
#define KEY_COUNT 4
#define BLEND_POSITION()                                                       \
    j = i * 3;                                                                 \
    njCnkInterpolatesSF3((NJS_POINT3 *)&p0[j], (NJS_POINT3 *)&p1[j],           \
                         (NJS_POINT3 *)&p2[j], (NJS_POINT3 *)&p3[j], point_t,  \
                         (NJS_POINT3 *)vertex);                                \
    vertex += _nj_cnk_shape_nextstep_
#else
#define KEY_COUNT 2
#define BLEND_POSITION()                                                       \
    j = i * 3;                                                                 \
    njCnkInterpolatesF3((NJS_POINT3 *)&p0[j], (NJS_POINT3 *)&p1[j],            \
                        (NJS_POINT3 *)vertex, point_t);                        \
    vertex += _nj_cnk_shape_nextstep_
#endif

void DRAW_SHAPE(NJS_CNK_OBJECT *object)
{
    Sint32 *original;
    Sint32 *buf;
    Sint32 *src_color;
    Float *src;
    Float *vertex;
    Float *normal;
    Sint32 *color;
    Sint32 count;
    Int found;
    Float point_t, normal_t;
    void *point_keys[KEY_COUNT];
    void *normal_keys[KEY_COUNT];
    /* nothing reads or writes color_keys. COPY_COLOR takes each vertex's color
     * from the model's own chunk */
    void *color_keys[2];
    NJS_MKEY_P *keys;
    Uint32 nb, frame, lower, upper, middle;
    Float *p0, *p1;
#ifdef SPLINE_SHAPE
    Float *p2, *p3;
#endif
    Float *n0, *n1;
    Sint32 i, j;

    if (object->model && !(object->evalflags & NJD_EVAL_HIDE)) {
        original = object->model->vlist;
#ifndef CNK_DREAM_PASSPORT
        if (original)
#endif
        {
#ifdef SPLINE_SHAPE
            src = (Float *)original;
            src_color = original;
#else
            src_color = original;
            src = (Float *)original;
#endif
            if (_nj_mot_shape_data_cnt_) {
                buf = (Sint32 *)_nj_shape_buf_;
                /* the vertex chunk's second word holds its vertex count in its
                 * top half */
                buf[0] = original[0];
                buf[1] = original[1];
                count = (Uint16)(buf[1] >> 16);
                /* START_SHAPE clears the flag. the first model a shape motion
                 * reaches then sets the layout by its chunk's type. every model
                 * after it must have a chunk of that type. INIT_SHAPE clears
                 * the key bits of any normals or colors the type lacks. it
                 * clears them all for a type it doesn't know */
                if (!_nj_cnk_shape_init_flag_) {
                    INIT_SHAPE((Uint16)buf[0]);
                    _nj_cnk_shape_init_flag_ = 1;
                }

#ifdef NONMATCHING
                /* the original leaves these unset here. each is read only where
                 * it is set below. a field's pointer is set where the layout
                 * has the field. a key's pointers and t are set where found
                 * has its bit */
                vertex = normal = NULL;
                color = NULL;
                point_t = normal_t = 0.0F;
                p0 = p1 = n0 = n1 = NULL;
#ifdef SPLINE_SHAPE
                p2 = p3 = NULL;
#endif
#endif
                found = 0;
                if (_nj_cnk_shape_v_ini_ != NO_FIELD) {
                    vertex = &_nj_shape_buf_[_nj_cnk_shape_v_ini_];
                }
                if (_nj_cnk_shape_n_ini_ != NO_FIELD) {
                    normal = &_nj_shape_buf_[_nj_cnk_shape_n_ini_];
                }
                if (_nj_cnk_shape_c_ini_ != NO_FIELD) {
                    color = (Sint32 *)&_nj_shape_buf_[_nj_cnk_shape_c_ini_];
                }

                if (_nj_mot_shape_data_type_ & NJD_MTYPE_VERT_4) {
                    keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
                    if (keys) {
                        FIND_SHAPE_KEY()
#ifdef SPLINE_SHAPE
                        point_t =
                            njCnkGetSplineKFdata(keys, lower, nb, point_keys);
#else
                        point_t =
                            njCnkGetLinearKFdata(keys, lower, nb, point_keys);
#endif
                        p0 = point_keys[0];
                        p1 = point_keys[1];
#ifdef SPLINE_SHAPE
                        p2 = point_keys[2];
                        p3 = point_keys[3];
#endif
                        found += SHAPE_POINTS;
                    }
                    _nj_shape_data_info_.factor++;
                }
                if (_nj_mot_shape_data_type_ & NJD_MTYPE_NORM_5) {
                    keys = _nj_shape_data_info_.p[_nj_shape_data_info_.factor];
                    if (keys) {
                        FIND_SHAPE_KEY()
                        normal_t =
                            njCnkGetLinearKFdata(keys, lower, nb, normal_keys);
                        n0 = normal_keys[0];
                        n1 = normal_keys[1];
                        found += SHAPE_NORMALS;
                    }
                    _nj_shape_data_info_.factor++;
                }

                switch (found) {
                case SHAPE_POINTS:
                    if (_nj_cnk_shape_c_ini_ != NO_FIELD) {
#ifdef SIMPLE_SHAPE
                        if (_nj_cnk_shape_n_ini_ != NO_FIELD) {
                            for (i = 0; i < count; i++) {
                                BLEND_POSITION();
                                COPY_NORMAL();
                                COPY_COLOR();
                                src += _nj_cnk_shape_nextstep_;
                                src_color += _nj_cnk_shape_nextstep_;
                            }
                        } else
#endif
                        {
                            for (i = 0; i < count; i++) {
                                BLEND_POSITION();
                                COPY_COLOR();
                                src_color += _nj_cnk_shape_nextstep_;
                            }
                        }
                    } else if (_nj_cnk_shape_n_ini_ != NO_FIELD) {
                        for (i = 0; i < count; i++) {
                            BLEND_POSITION();
                            COPY_NORMAL();
                            src += _nj_cnk_shape_nextstep_;
                        }
                    } else {
                        for (i = 0; i < count; i++) {
                            BLEND_POSITION();
                        }
                    }
                    break;
                case SHAPE_NORMALS:
#ifdef SIMPLE_SHAPE
                    if (_nj_cnk_shape_c_ini_ != NO_FIELD) {
                        for (i = 0; i < count; i++) {
                            COPY_POSITION();
                            BLEND_NORMAL();
                            COPY_COLOR();
                            src += _nj_cnk_shape_nextstep_;
                            src_color += _nj_cnk_shape_nextstep_;
                        }
                    } else
#endif
                    {
                        for (i = 0; i < count; i++) {
                            COPY_POSITION();
                            BLEND_NORMAL();
                            src += _nj_cnk_shape_nextstep_;
                        }
                    }
                    break;
                case SHAPE_BOTH:
#ifdef SIMPLE_SHAPE
                    if (_nj_cnk_shape_c_ini_ != NO_FIELD) {
                        for (i = 0; i < count; i++) {
                            BLEND_POSITION();
                            BLEND_NORMAL();
                            COPY_COLOR();
                            src_color += _nj_cnk_shape_nextstep_;
                        }
                    } else
#endif
                    {
                        for (i = 0; i < count; i++) {
                            BLEND_POSITION();
                            BLEND_NORMAL();
                        }
                    }
#ifdef SIMPLE_SHAPE
                    goto bind;
#else
                break;
#endif
                default:
                    goto draw;
                }
#ifdef SIMPLE_SHAPE
            bind:
#endif
                /* NJD_CE ends the list, in the word after the last vertex */
                object->model->vlist = buf;
                (buf + _nj_cnk_shape_nextstep_ * count)[CHUNK_HEADER_WORDS] =
                    NJD_CE;
                goto draw;
            }
        }
    draw:
        _nj_cnk_draw_model_(object->model);
        object->model->vlist = original;
    }
}

#undef KEY_COUNT
#undef BLEND_POSITION
