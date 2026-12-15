#include "ninja/njcnkmodel.h"
#include "ninja/njcnksimpletable.h"

#define BUMP_MODE (COLOR_MODE_TEXTURE | COLOR_MODE_OFFSET)
#define BUMP_TRANS ((COLOR_MODE_TRANS & ~COLOR_MODE_GOURAUD) | BUMP_MODE)
#define BUMP_OPAQUE ((COLOR_MODE_OPAQUE & ~COLOR_MODE_GOURAUD) | BUMP_MODE)

void njSetkmCnkBlendMode(Uint32 attr);
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n);
Int njCnkModelClip(NJS_CNK_MODEL *model);

extern Int _nj_flat_model_flag_;
extern NJS_ARGB _nj_lcolor_simple;
extern CnkVertexParams _nj_vertex_simple;
extern Float _nj_cnk_simple_bump_tex_vector_[6];
extern Int _nj_cnk_clip_num_;
extern Int _nj_cnk_clip_vtx_;
extern Int _nj_cnk_plist_stack_cnt_;
extern Sint16 *_nj_cnk_polygon_cache_tbl_[];

/* the diffuse and specular colors of the last material chunks that hold them,
 * as njCnkSetMaterial writes them. nothing reads or writes ambient_color: the
 * strips take their ambient level from _nj_vertex_simple.ambient. its 16 bytes
 * are part of the original's data all the same */
static Float diffuse[4] = {1.0F, 1.0F, 1.0F, 1.0F};
static Float ambient_color[4] = {0.0F, 0.0F, 0.0F, 0.0F};
static Float specular[4] = {0.0F, 0.0F, 0.0F, 0.0F};
static Int intensity;
static Int bump;

void njCnkSetSimpleLight(Float x, Float y, Float z)
{
    _nj_vertex_simple.light.x = x;
    _nj_vertex_simple.light.y = y;
    _nj_vertex_simple.light.z = z;
    _nj_vertex_simple.scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    _nj_vertex_simple.scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    _nj_vertex_simple.cx = _nj_screen_.cx;
    _nj_vertex_simple.cy = _nj_screen_.cy;
}

void njCnkSetSimpleLightIntensity(Float inten, Float ambient)
{
    _nj_vertex_simple.scale = -inten;
    _nj_vertex_simple.ambient = ambient;
}

void njCnkSetSimpleLightColor(Float r, Float g, Float b)
{
    _nj_lcolor_simple.r = r;
    _nj_lcolor_simple.g = g;
    _nj_lcolor_simple.b = b;
}

/* color is the diffuse color, with r, g and b times _nj_lcolor_simple's unless
 * flags has unlit. an NJD_CS strip without ENV_MAP passes IGNORE_AMBIENT, so
 * under IGNORE_LIGHT alone it still takes the light's color */
#define DIFFUSE_COLOR(unlit)                                                   \
    if (flags & (unlit)) {                                                     \
        color[0] = diffuse[0];                                                 \
        color[1] = diffuse[1];                                                 \
        color[2] = diffuse[2];                                                 \
        color[3] = diffuse[3];                                                 \
    } else {                                                                   \
        color[0] = diffuse[0];                                                 \
        color[1] = diffuse[1] * _nj_lcolor_simple.r;                           \
        color[2] = diffuse[2] * _nj_lcolor_simple.g;                           \
        color[3] = diffuse[3] * _nj_lcolor_simple.b;                           \
    }

#define START_TEXTURE_INTENSITY()                                              \
    if (flags & USE_ALPHA) {                                                   \
        if (flags & IGNORE_SPECULAR) {                                         \
            vertex = njStartVertexTexTransIntens(color);                       \
        } else {                                                               \
            vertex = njStartVertexTexTransIntensH(color, specular);            \
        }                                                                      \
    } else {                                                                   \
        if (flags & IGNORE_SPECULAR) {                                         \
            vertex = njStartVertexTexOpaqueIntens(color);                      \
        } else {                                                               \
            vertex = njStartVertexTexOpaqueIntensH(color, specular);           \
        }                                                                      \
    }

void njCnkSimplePlist(Sint16 *plist, Int clipnum, NJS_CNK_SIMPLE_BUF *vbuf)
{
    Sint16 head;
    register Sint16 type;
    Sint16 flags;
    register Sint16 cache;
    register Int size;
    register Int info;
    Int texture_format;
    Uint32 *kmp;
    register Float *vec;
    register Uint32 *vertex;
    Float ambient;
    Float uv_scale;
    Float color[4];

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
                njCnkSimplePlist(_nj_cnk_polygon_cache_tbl_[cache], clipnum,
                                 vbuf);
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
                    vec = _nj_cnk_simple_bump_tex_vector_;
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
        if (clipnum < _nj_cnk_clip_vtx_) {
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CNK_CONSTANT_ATTR) {
                flags &= _nj_constant_attr_and_;
                flags |= _nj_constant_attr_or_;
            }
            /* flags indexes _njCnkFunctionS and _njCnkFunctionClipS, whose 128
             * rows take flag bits 0 to 6. flags is signed, so bit 7 must stay
             * clear after _nj_constant_attr_and_ and _nj_constant_attr_or_ */
            flags >>= 8;
            if (flags & IGNORE_AMBIENT) {
                ambient = 0.0F;
            } else {
                ambient = _nj_vertex_simple.ambient;
            }
            if (flags & IGNORE_LIGHT) {
                ambient = 1.0F;
            }
            _nj_flat_model_flag_ = 0;
            kmp = NULL;
            if (flags & FLAT_SHADE) {
                _nj_flat_model_flag_ = 1;
            }
            switch (type) {
            case NJD_CS_UVN:
            case NJD_CS_UVH:
                if (bump) {
                    Uint32 *vertex;
                    register Float uv_scale;

                    if (flags & USE_ALPHA) {
                        njSetkmColorMode(BUMP_TRANS);
                        _nj_lcolor_simple.a = diffuse[0];
                        vertex = njStartVertexTexTrans();
                    } else {
                        njSetkmColorMode(BUMP_OPAQUE);
                        vertex = njStartVertexTexOpaque();
                    }
                    uv_scale =
                        type == NJD_CS_UVN ? 1.0F / 256.0F : 1.0F / 1024.0F;
                    if (clipnum) {
                        kmp = _njCnkBumpFunctionClipS[0](
                            plist, vbuf, info, vertex, ambient, uv_scale);
                    } else {
                        kmp = _njCnkBumpFunctionS[0](plist, vbuf, info, vertex,
                                                     ambient, uv_scale);
                    }
                } else if (intensity) {
                    if (_nj_control_3d_flag_ &
                        NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL) {
                        if (flags & IGNORE_LIGHT) {
                            color[0] = diffuse[0];
                            color[1] = 1.0F;
                            color[2] = 1.0F;
                            color[3] = 1.0F;
                        } else {
                            color[0] = diffuse[0];
                            color[1] = _nj_lcolor_simple.r;
                            color[2] = _nj_lcolor_simple.g;
                            color[3] = _nj_lcolor_simple.b;
                        }
                    } else {
                        DIFFUSE_COLOR(IGNORE_LIGHT)
                    }
                    njSetkmColorMode(_njCnkFunctionS[flags].tex_mode_intens);
                    START_TEXTURE_INTENSITY()
                    uv_scale =
                        type == NJD_CS_UVN ? 1.0F / 256.0F : 1.0F / 1024.0F;
                    if (clipnum) {
                        kmp = _njCnkFunctionClipS[flags].tex_intens(
                            plist, vbuf, info, vertex, ambient, uv_scale);
                    } else {
                        kmp = _njCnkFunctionS[flags].tex_intens(
                            plist, vbuf, info, vertex, ambient, uv_scale);
                    }
                } else {
                    njSetkmColorMode(_njCnkFunctionS[flags].tex_mode);
                    if (flags & USE_ALPHA) {
                        vertex = njStartVertexTexTrans();
                    } else {
                        vertex = njStartVertexTexOpaque();
                    }
                    uv_scale =
                        type == NJD_CS_UVN ? 1.0F / 256.0F : 1.0F / 1024.0F;
                    if (clipnum) {
                        kmp = _njCnkFunctionClipS[flags].tex(plist, vbuf, info,
                                                             vertex, uv_scale);
                    } else {
                        kmp = _njCnkFunctionS[flags].tex(plist, vbuf, info,
                                                         vertex, uv_scale);
                    }
                }
                break;
            case NJD_CS:
                if (flags & ENV_MAP) {
                    if (intensity) {
                        DIFFUSE_COLOR(IGNORE_LIGHT)
                        njSetkmColorMode(_njCnkFunctionS[flags].mode_intens);
                        START_TEXTURE_INTENSITY()
                        if (clipnum) {
                            kmp = _njCnkFunctionClipS[flags].poly_intens(
                                plist, vbuf, info, vertex, ambient);
                        } else {
                            kmp = _njCnkFunctionS[flags].poly_intens(
                                plist, vbuf, info, vertex, ambient);
                        }
                    } else {
                        njSetkmColorMode(_njCnkFunctionS[flags].mode);
                        if (flags & USE_ALPHA) {
                            vertex = njStartVertexTexTrans();
                        } else {
                            vertex = njStartVertexTexOpaque();
                        }
                        if (clipnum) {
                            kmp = _njCnkFunctionClipS[flags].poly(plist, vbuf,
                                                                  info, vertex);
                        } else {
                            kmp = _njCnkFunctionS[flags].poly(plist, vbuf, info,
                                                              vertex);
                        }
                    }
                } else {
                    if (intensity) {
                        DIFFUSE_COLOR(IGNORE_AMBIENT)
                        njSetkmColorMode(_njCnkFunctionS[flags].mode_intens);
                        if (flags & USE_ALPHA) {
                            vertex = njStartVertexNonTexTransIntens(color);
                        } else {
                            vertex = njStartVertexNonTexOpaqueIntens(color);
                        }
                        if (clipnum) {
                            kmp = _njCnkFunctionClipS[flags].poly_intens(
                                plist, vbuf, info, vertex, ambient);
                        } else {
                            kmp = _njCnkFunctionS[flags].poly_intens(
                                plist, vbuf, info, vertex, ambient);
                        }
                    } else {
                        njSetkmColorMode(_njCnkFunctionS[flags].mode);
                        if (flags & USE_ALPHA) {
                            vertex = njStartVertexNonTexTrans();
                        } else {
                            vertex = njStartVertexNonTexOpaque();
                        }
                        if (clipnum) {
                            kmp = _njCnkFunctionClipS[flags].poly(plist, vbuf,
                                                                  info, vertex);
                        } else {
                            kmp = _njCnkFunctionS[flags].poly(plist, vbuf, info,
                                                              vertex);
                        }
                    }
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
}

void njCnkSimpleVlist(Sint16 *data, NJS_CNK_SIMPLE_BUF *vbuf)
{
    register Int head;
    register Int size;
    Int offset;
    register Int nbvertex;
    register Int kind;
    Int nv;
    NJS_CNK_SIMPLE_BUF *buf;

    while ((head = *data++) != NJD_CE) {
        size = (Uint16)*data++;
        offset = *data++;
        nbvertex = *data++;
        if (!(head & CONTINUED)) {
            _nj_cnk_clip_num_ = 0;
            _nj_cnk_clip_vtx_ = 0;
        }
        head &= ~CONTINUED;
        _nj_vertex_simple.count = nbvertex;
        _nj_vertex_simple.source = data;
        buf = &vbuf[offset];
        _nj_vertex_simple.destination = buf;
        _nj_vertex_simple.queue = SQ_ADDRESS(buf);
        QACR0 = QACR1 = SQ_AREA(buf);
        kind = head & 0xff;
        _nj_calc_vertex_ += nbvertex;
        if (kind != NJD_CV_VN_NF) {
            nv = _njCnkVertexFuncTableS[kind - NJD_VERTOFF].vertex(
                &_nj_vertex_simple);
        } else {
            nv = njCnkSimpleVertexVNNF(&_nj_vertex_simple, head);
        }
        intensity = _njCnkVertexFuncTableS[kind - NJD_VERTOFF].intens;
        _nj_cnk_clip_num_ += nv;
        /* only pass 2 of an NJD_CV_VN_NF chunk adds its vertices to
         * _nj_cnk_clip_vtx_: passes 0 and 1 project none */
        if ((head & PASS_BITS) == LAST_PASS || kind != NJD_CV_VN_NF) {
            _nj_cnk_clip_vtx_ += nbvertex;
        }
        /* size counts the chunk's 32-bit words after its header and size.
         * data has passed the first of them, offset and count */
        data += size * 2 - 2;
    }
}

/* draw model and return 0. under NJD_CONTROL_3D_MODEL_CLIP, it draws nothing
 * for a model with r above 0 that njCnkModelClip culls. it then returns -1 */
Int _njCnkSimpleDrawModel(NJS_CNK_MODEL *model)
{
    register Sint32 *vlist;
    NJS_CNK_SIMPLE_BUF *vbuf;
    Sint16 *plist;
    Int clipnum;

    vbuf = (NJS_CNK_SIMPLE_BUF *)_nj_vertex_buf_;
    vlist = model->vlist;
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F &&
        njCnkModelClip(model)) {
        return -1;
    }
    if (vlist) {
        njCnkSimpleVlist((Sint16 *)vlist, vbuf);
    }
    plist = model->plist;
    clipnum = _nj_cnk_clip_num_;
    if (plist) {
        njCnkSimplePlist(plist, clipnum, vbuf);
    }
    return 0;
}

void _njCnkSimpleDrawObject(NJS_CNK_OBJECT *object)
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
                _njCnkSimpleDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                _njCnkSimpleDrawObject(object->child);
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
                clipped = _njCnkSimpleDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    _njCnkSimpleDrawObject(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    } while (object);
}

void njCnkSimpleDrawModel(NJS_CNK_MODEL *model)
{
    njGetkmPointer();
    _njCnkSimpleDrawModel(model);
    njSetkmPointer();
}

void njCnkSimpleDrawObject(NJS_CNK_OBJECT *object)
{
    njGetkmPointer();
    prefetch(object);
    _njCnkSimpleDrawObject(object);
    njSetkmPointer();
}
