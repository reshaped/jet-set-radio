#include "ninja/njcnkmodel.h"
#include "ninja/njcnkeasyvertex.h"
#include "ninja/njcnkparams.h"

#define TEXTURE_INTENSITY (COLOR_MODE_TEXTURE | COLOR_MODE_INTENSITY)
#define TEXTURE_SPECULAR (TEXTURE_INTENSITY | COLOR_MODE_OFFSET)
#define BUMP_MODE (COLOR_MODE_TEXTURE | COLOR_MODE_OFFSET)
#define BUMP_TRANS ((COLOR_MODE_TRANS & ~COLOR_MODE_GOURAUD) | BUMP_MODE)
#define BUMP_OPAQUE ((COLOR_MODE_OPAQUE & ~COLOR_MODE_GOURAUD) | BUMP_MODE)

#define UV_SCALE (type == NJD_CS_UVN ? 1.0F / 256.0F : 1.0F / 1024.0F)

#define SET_MODE(mode)                                                         \
    if (flags & FLAT_SHADE) {                                                  \
        njSetkmColorMode((mode) & ~COLOR_MODE_GOURAUD);                        \
    } else {                                                                   \
        njSetkmColorMode(mode);                                                \
    }

void njSetkmCnkBlendMode(Uint32 attr);
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n);
Uint32 *njCnkEasyPolygonClip(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                             Uint32 *vertex);
Uint32 *njCnkEasyPolygon(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                         Uint32 *vertex);
Uint32 *njCnkEasyTextureBumpClip(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                                 Uint32 *vertex, Float uv_scale);
Uint32 *njCnkEasyTextureBump(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                             Uint32 *vertex, Float uv_scale);
Uint32 *njCnkEasyTextureClip(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                             Uint32 *vertex, Float uv_scale);
Uint32 *njCnkEasyTexture(Sint16 *plist, EasyVertex *vbuf, Uint32 info,
                         Uint32 *vertex, Float uv_scale);
/* the Easy draws' vertex transforms, which njCnkEasyVlist picks by a vertex
 * chunk's type. several types share one, and a type it doesn't list takes none.
 *
 * each takes work->count vertices from work->source through XMTRX. it writes
 * them as EasyVertex records at work->destination, through the store queue at
 * work->queue. it returns how many have z at most 1.
 *
 * a lit transform turns work->light, times work->scale, into model space by
 * the transpose of XMTRX's 3x3 part. a vertex's intensity is work->ambient plus
 * that light's dot product with its normal, and at least work->ambient.
 * njCnkEasyVertexVNNF's comment says where it differs */
Int njCnkEasyVertexSHVN(CnkVertexParams *work);
Int njCnkEasyVertexSHV(CnkVertexParams *work);
Int njCnkEasyVertexV1(CnkVertexParams *work);
Int njCnkEasyVertexVD8(CnkVertexParams *work);
Int njCnkEasyVertexVI(CnkVertexParams *work);
Int njCnkEasyVertexVN1(CnkVertexParams *work);
Int njCnkEasyVertexVND8(CnkVertexParams *work);
Int njCnkEasyVertexVNNF(CnkVertexParams *work, Uint32 header);
Int njCnkEasyVertexVNX1(CnkVertexParams *work);
Int njCnkEasyVertexVNX(CnkVertexParams *work);
Int njCnkEasyVertexVN(CnkVertexParams *work);
Int njCnkEasyVertexV(CnkVertexParams *work);
Int njCnkModelClip(NJS_CNK_MODEL *model);

extern Int _nj_flat_model_flag_;
extern NJS_ARGB _nj_lcolor_easy;
extern CnkVertexParams _nj_vertex_easy;
extern Int _nj_cnk_easy_vtype_;
extern Float _nj_cnk_easy_bump_tex_vector_[6];
extern Int _nj_cnk_clip_num_;
extern Int _nj_cnk_clip_vtx_;
extern Int _nj_cnk_plist_stack_cnt_;
extern Sint16 *_nj_cnk_polygon_cache_tbl_[];

static Float diffuse[4] = {1.0F, 1.0F, 1.0F, 1.0F};
static Float specular[4] = {0.0F, 0.0F, 0.0F, 0.0F};
static Int bump;

void njCnkSetEasyLight(Float x, Float y, Float z)
{
    _nj_vertex_easy.light.x = x;
    _nj_vertex_easy.light.y = y;
    _nj_vertex_easy.light.z = z;
    _nj_vertex_easy.scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    _nj_vertex_easy.scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    _nj_vertex_easy.cx = _nj_screen_.cx;
    _nj_vertex_easy.cy = _nj_screen_.cy;
}

void njCnkSetEasyLightIntensity(Float inten, Float ambient)
{
    _nj_vertex_easy.scale = -inten;
    _nj_vertex_easy.ambient = ambient;
}

void njCnkSetEasyLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_easy.r = r;
    _nj_lcolor_easy.g = g;
    _nj_lcolor_easy.b = b;
}

void njCnkEasyPlist(Sint16 *plist, Int vtype, Int clipnum, EasyVertex *vbuf)
{
    register Sint16 head;
    Sint16 flags;
    register Sint16 type;
    register Sint16 cache;
    register Int size;
    register Int info;
    register Int texture_format;
    register Uint32 *kmp;
    register Float *vec;
    register Uint32 *vertex;
    register Float *light;
    Float color[4];

    bump = 0;
    while ((head = *plist++) != NJD_CE) {
        type = head & 0xff;
        if (type < NJD_TINYOFF) {
            switch (type) {
            case NJD_CB_BA:
                njSetkmCnkBlendMode(head);
                break;
            case NJD_CB_DA:
                break;
            case NJD_CB_EXP:
                break;
            case NJD_CB_CP:
                cache = (head >> 8) & 0xff;
                _nj_cnk_polygon_cache_tbl_[cache] = plist;
                _nj_cnk_plist_stack_cnt_++;
                return;
            case NJD_CB_DP:
                cache = (head >> 8) & 0xff;
                njCnkEasyPlist(_nj_cnk_polygon_cache_tbl_[cache], vtype,
                               clipnum, vbuf);
                _nj_cnk_plist_stack_cnt_--;
                break;
            }
            continue;
        }
        if (type < NJD_MATOFF) {
            texture_format = njSetkmCnkTextureNum(head, *plist++);
            bump = 0;
            /* a bump texture can take its u and v axes from the next chunk.
             * the draw reads them there if the chunk's type has bit 3 or 4
             * set. they are six Sint16 fractions of AXIS_UNIT, after the
             * chunk's header and size */
            if ((texture_format & NJD_TEXFMT_COLOR_MASK) == NJD_TEXFMT_BUMP) {
                if (*plist & 0x18) {
                    plist += 2;
                    vec = _nj_cnk_easy_bump_tex_vector_;
                    *vec++ = (Float)*plist++ / AXIS_UNIT;
                    *vec++ = (Float)*plist++ / AXIS_UNIT;
                    *vec++ = (Float)*plist++ / AXIS_UNIT;
                    *vec++ = (Float)*plist++ / AXIS_UNIT;
                    *vec++ = (Float)*plist++ / AXIS_UNIT;
                    *vec = (Float)*plist++ / AXIS_UNIT;
                    bump = 1;
                }
            }
            continue;
        }
        if (type < NJD_STRIPOFF) {
            size = *plist++;
            njCnkSetMaterial(head, (Uint32 *)plist, (NJS_ARGB *)diffuse, NULL,
                             (NJS_ARGB *)specular);
            plist += size;
            prefetch(plist);
            continue;
        }

        flags = head;
        size = (Uint16)*plist++;
        info = *plist++;
        /* clipnum counts the vertices with z at most 1, of the
         * _nj_cnk_clip_vtx_ that njCnkEasyVlist counted. a strip is dropped
         * when all are, and goes to a Clip draw when any is */
        if (clipnum < _nj_cnk_clip_vtx_) {
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CNK_CONSTANT_ATTR) {
                flags &= _nj_constant_attr_and_;
                flags |= _nj_constant_attr_or_;
            }
            flags >>= 8;
            kmp = NULL;
            _nj_flat_model_flag_ = 0;
            if (flags & FLAT_SHADE) {
                _nj_flat_model_flag_ = 1;
            }
            switch (type) {
            case NJD_CS_UVN:
            case NJD_CS_UVH:
                if (bump) {
                    if (flags & USE_ALPHA) {
                        njSetkmColorMode(BUMP_TRANS);
                        _nj_lcolor_easy.a = diffuse[0];
                        vertex = njStartVertexTexTrans();
                    } else {
                        njSetkmColorMode(BUMP_OPAQUE);
                        vertex = njStartVertexTexOpaque();
                    }
                    if (clipnum) {
                        kmp = njCnkEasyTextureBumpClip(plist, vbuf, info,
                                                       vertex, UV_SCALE);
                    } else {
                        kmp = njCnkEasyTextureBump(plist, vbuf, info, vertex,
                                                   UV_SCALE);
                    }
                } else {
                    void *(*start_trans)(void) = njStartVertexTexTrans;

                    if (vtype != NJD_CV_D8) {
                        light = (Float *)&_nj_lcolor_easy;
                        if (flags & USE_ALPHA) {
                            if (flags & IGNORE_SPECULAR) {
                                SET_MODE(COLOR_MODE_TRANS | TEXTURE_INTENSITY);
                                light[0] = diffuse[0];
                                vertex = njStartVertexTexTransIntens(light);
                            } else {
                                SET_MODE(COLOR_MODE_TRANS | TEXTURE_SPECULAR);
                                light[0] = diffuse[0];
                                vertex = njStartVertexTexTransIntensH(light,
                                                                      specular);
                            }
                        } else {
                            if (flags & IGNORE_SPECULAR) {
                                SET_MODE(COLOR_MODE_OPAQUE | TEXTURE_INTENSITY);
                                vertex = njStartVertexTexOpaqueIntens(light);
                            } else {
                                SET_MODE(COLOR_MODE_OPAQUE | TEXTURE_SPECULAR);
                                vertex = njStartVertexTexOpaqueIntensH(
                                    light, specular);
                            }
                        }
                    } else {
                        if (flags & USE_ALPHA) {
                            SET_MODE(COLOR_MODE_TRANS | COLOR_MODE_TEXTURE);
                            _nj_lcolor_easy.a = diffuse[0];
                            vertex = start_trans();
                        } else {
                            SET_MODE(COLOR_MODE_OPAQUE | COLOR_MODE_TEXTURE);
                            vertex = njStartVertexTexOpaque();
                        }
                    }
                    if (clipnum) {
                        kmp = njCnkEasyTextureClip(plist, vbuf, info, vertex,
                                                   UV_SCALE);
                    } else {
                        kmp = njCnkEasyTexture(plist, vbuf, info, vertex,
                                               UV_SCALE);
                    }
                }
                break;
            case NJD_CS:
                if (vtype != NJD_CV_D8) {
                    color[0] = diffuse[0];
                    color[1] = diffuse[1] * _nj_lcolor_easy.r;
                    color[2] = diffuse[2] * _nj_lcolor_easy.g;
                    color[3] = diffuse[3] * _nj_lcolor_easy.b;
                    light = color;
                    if (flags & USE_ALPHA) {
                        SET_MODE(COLOR_MODE_TRANS | COLOR_MODE_INTENSITY);
                        vertex = njStartVertexNonTexTransIntens(light);
                    } else {
                        SET_MODE(COLOR_MODE_OPAQUE | COLOR_MODE_INTENSITY);
                        vertex = njStartVertexNonTexOpaqueIntens(light);
                    }
                } else {
                    if (flags & USE_ALPHA) {
                        SET_MODE(COLOR_MODE_TRANS);
                        vertex = njStartVertexNonTexTrans();
                    } else {
                        SET_MODE(COLOR_MODE_OPAQUE);
                        vertex = njStartVertexNonTexOpaque();
                    }
                }
                if (clipnum) {
                    kmp = njCnkEasyPolygonClip(plist, vbuf, info, vertex);
                } else {
                    kmp = njCnkEasyPolygon(plist, vbuf, info, vertex);
                }
                break;
            }
            if (kmp) {
                njEndVertex(kmp);
            }
        }
        plist += size - 1;
        prefetch(plist);
    }
    if (0) {
        if (clipnum) {
        }
    }
}

/* transform each vertex chunk of data into vbuf, and return the last chunk's
 * header without CONTINUED. for a last chunk of NJD_CV_VN_D8 it returns
 * NJD_CV_D8, which sends the model's strips down njCnkEasyPlist's D8 paths */
Int njCnkEasyVlist(Sint16 *data, EasyVertex *vbuf)
{
    register Sint32 head;
    register Int size;
    /* @bug njCnkEasyVlist returns type uninitialized for a list without
     * chunks */
    Sint32 type;
    Sint32 offset;
    register Sint32 nbvertex;
    Sint32 nv;
    EasyVertex *buf;

#ifdef NONMATCHING
    type = NJD_CE;
#endif
    while ((head = *data++) != NJD_CE) {
        size = (Uint16)*data++;
        type = head;
        offset = *data++;
        nbvertex = *data++;
        if (!(type & CONTINUED)) {
            _nj_cnk_clip_num_ = 0;
            _nj_cnk_clip_vtx_ = 0;
        }
        type &= ~CONTINUED;
        _nj_vertex_easy.count = nbvertex;
        _nj_vertex_easy.source = data;
        buf = &vbuf[offset];
        _nj_vertex_easy.destination = buf;
        _nj_vertex_easy.queue = SQ_ADDRESS(buf);
        QACR0 = QACR1 = SQ_AREA(buf);
        _nj_calc_vertex_ += nbvertex;
        switch (type & 0xff) {
        case NJD_CV_VN:
            nv = njCnkEasyVertexVN(&_nj_vertex_easy);
            break;
        case NJD_CV_VN_D8:
            nv = njCnkEasyVertexVND8(&_nj_vertex_easy);
            type = NJD_CV_D8;
            break;
        case NJD_CV_VN_NF:
            nv = njCnkEasyVertexVNNF(&_nj_vertex_easy, type);
            break;
        case NJD_CV_VN_UF:
        case NJD_CV_VN_S5:
        case NJD_CV_VN_S4:
        case NJD_CV_VN_IN:
            nv = njCnkEasyVertexVN1(&_nj_vertex_easy);
            break;
        case NJD_CV:
            nv = njCnkEasyVertexV(&_nj_vertex_easy);
            break;
        case NJD_CV_UF:
        case NJD_CV_NF:
        case NJD_CV_S5:
        case NJD_CV_S4:
            nv = njCnkEasyVertexV1(&_nj_vertex_easy);
            break;
        case NJD_CV_VNX:
            nv = njCnkEasyVertexVNX(&_nj_vertex_easy);
            break;
        case NJD_CV_VNX_D8:
        case NJD_CV_VNX_UF:
            nv = njCnkEasyVertexVNX1(&_nj_vertex_easy);
            break;
        case NJD_CV_SH:
            nv = njCnkEasyVertexSHV(&_nj_vertex_easy);
            break;
        case NJD_CV_VN_SH:
            nv = njCnkEasyVertexSHVN(&_nj_vertex_easy);
            break;
        case NJD_CV_IN:
            nv = njCnkEasyVertexVI(&_nj_vertex_easy);
            break;
        case NJD_CV_D8:
            nv = njCnkEasyVertexVD8(&_nj_vertex_easy);
            break;
        default:
            nv = 0;
            break;
        }
        _nj_cnk_clip_num_ += nv;
        /* only pass 2 of an NJD_CV_VN_NF chunk adds its vertices to
         * _nj_cnk_clip_vtx_: passes 0 and 1 project none */
        if ((type & PASS_BITS) == LAST_PASS || (type & 0xff) != NJD_CV_VN_NF) {
            _nj_cnk_clip_vtx_ += nbvertex;
        }
        /* size counts the chunk's 32-bit words after its header and size.
         * data has passed the first of them, offset and count */
        data += size * 2 - 2;
    }
    return type;
}

/* draw model and return 0. under NJD_CONTROL_3D_MODEL_CLIP, it draws nothing
 * for a model with r above 0 that njCnkModelClip culls. it then returns -1 */
Int _njCnkEasyDrawModel(NJS_CNK_MODEL *model)
{
    register EasyVertex *vbuf;
    register Sint32 *vlist;
    Sint16 *plist;
    /* @bug a model without a vertex list leaves vtype uninitialized, and
     * njCnkEasyPlist reads it */
    Int vtype;
    register Uint32 clipnum;

    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F &&
        njCnkModelClip(model)) {
        return -1;
    }
    vbuf = (EasyVertex *)_nj_vertex_buf_;
#ifdef NONMATCHING
    vtype = NJD_CE;
#endif
    if ((vlist = model->vlist) != 0) {
        vtype = njCnkEasyVlist((Sint16 *)vlist, vbuf);
    }
    clipnum = _nj_cnk_clip_num_;
    if ((plist = model->plist) != 0) {
        _nj_cnk_easy_vtype_ = vtype;
        njCnkEasyPlist(plist, vtype, clipnum, vbuf);
    }
    return 0;
}

void _njCnkEasyDrawObject(NJS_CNK_OBJECT *object)
{
    register Uint32 flags;
    /* @bug a hidden node with NJD_EVAL_CLIP tests clipped without setting it,
     * unless it has NJD_EVAL_BREAK or all three UNIT_ bits. a node that rotates
     * has set clipped to its own NJD_EVAL_ZXY_ANG bit. otherwise clipped holds
     * what an earlier sibling left, or is uninitialized */
    register Int clipped;

    do {
        flags = object->evalflags;
        if ((flags & UNIT_TRANSFORM) == UNIT_TRANSFORM) {
            if (!(flags & NJD_EVAL_HIDE)) {
                _njCnkEasyDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                _njCnkEasyDrawObject(object->child);
            }
        } else {
            njPushMatrixEx();
            if (!(flags & NJD_EVAL_UNIT_POS)) {
                njTranslateEx((NJS_VECTOR *)object->pos);
            }
            if (!(flags & NJD_EVAL_UNIT_ANG)) {
                clipped = flags & NJD_EVAL_ZXY_ANG;
                njRotateEx(object->ang, clipped);
            }
            if (!(flags & NJD_EVAL_UNIT_SCL)) {
                njScaleEx((NJS_VECTOR *)object->scl);
            }
#ifdef NONMATCHING
            /* in the port, a hidden node never clips its children */
            clipped = 0;
#endif
            if (!(flags & NJD_EVAL_HIDE)) {
                clipped = _njCnkEasyDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    _njCnkEasyDrawObject(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    } while (object);
}

void njCnkEasyDrawModel(NJS_CNK_MODEL *model)
{
    njGetkmPointer();
    _njCnkEasyDrawModel(model);
    njSetkmPointer();
}

void njCnkEasyDrawObject(NJS_CNK_OBJECT *object)
{
    njGetkmPointer();
    prefetch(object);
    _njCnkEasyDrawObject(object);
    njSetkmPointer();
}
