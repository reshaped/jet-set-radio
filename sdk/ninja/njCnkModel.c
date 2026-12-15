#include "ninja/njcnkdispatch.h"
#include "ninja/njcnksimplebuf.h"

extern Sint16 *_nj_cnk_polygon_cache_tbl_[];

void njGetChunkLightDistance(NJS_POINT3 *point, Float radius);
void njSetChunkLightQueue(void);
void njResetChunkLightQueue(void);
void njCalcChunkLightMaterials(void);
void njCheckChunkLightMaterials(Int attr);
void njSetkmCnkBlendMode(Uint32 attr);
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n);
Int njCnkNormalVlist(Sint16 *list, NJS_CNK_VERTEX_BUF *vertices);
void njCnkNormalPlist(Sint16 *list, Int vertex_header, Int clipped,
                      NJS_CNK_VERTEX_BUF *vertices);

static ChunkVertexArgs args;
static Int clip_count;

/* draw model and return 0. it draws nothing for a model whose bounding sphere
 * is out of view, by njCnkModelClip's tests. it then returns -1 */
Int _njCnkDrawModel(NJS_CNK_MODEL *model)
{
    register NJS_CNK_VERTEX_BUF *vertices;
    register Sint16 *list;
    NJS_POINT3 pos;
    register Int clipped;
    register Float r;
    register Float scale_x;
    register Float scale_y;
    register Float d;
    register Float bound;
    register Float cx;
    /* @bug a model without a vertex list leaves vertex_header uninitialized,
     * and a D8 strip reads it */
    Int vertex_header;

    list = (Sint16 *)model->vlist;
    vertices = (NJS_CNK_VERTEX_BUF *)_nj_vertex_buf_;
    njCalcPoint(NULL, &model->center, &pos);
    r = model->r;
    if (pos.z + r <= _nj_near_clip_) {
        return -1;
    }
    if (pos.z - r > _nj_far_clip_) {
        return -1;
    }
    scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    d = 1.0F / (pos.z + r);
    bound = scale_x * (pos.x - r) * d + (cx = _nj_screen_.cx);
    if (bound > _nj_2d_clip_[1].x) {
        return -1;
    }
    bound = scale_x * (pos.x + r) * d + cx;
    if (bound < _nj_2d_clip_[0].x) {
        return -1;
    }
    bound = scale_y * (pos.y - r) * d + _nj_screen_.cy;
    if (bound > _nj_2d_clip_[1].y) {
        return -1;
    }
    bound = scale_y * (pos.y + r) * d + _nj_screen_.cy;
    if (bound < _nj_2d_clip_[0].y) {
        return -1;
    }

    _nj_depth_enable_ = 0;
    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_DEPTH_QUEUE) {
        if (pos.z + r > _nj_depth_near_) {
            _nj_depth_enable_ = 1;
        }
    }

    njGetChunkLightDistance(&pos, r);
#ifdef NONMATCHING
    vertex_header = NJD_CE;
#endif
    if (list) {
        vertex_header = njCnkNormalVlist(list, vertices);
    }
    list = model->plist;
    clipped = clip_count;
    if (list) {
        njCnkNormalPlist(list, vertex_header, clipped, vertices);
    }
    return 0;
}

void _njCnkDrawObject(NJS_CNK_OBJECT *object)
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
                _njCnkDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                _njCnkDrawObject(object->child);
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
                clipped = _njCnkDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    _njCnkDrawObject(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    } while (object);
}

void njCnkDrawModel(NJS_CNK_MODEL *model)
{
    njSetChunkLightQueue();
    njGetkmPointer();
    _njCnkDrawModel(model);
    njSetkmPointer();
    njResetChunkLightQueue();
}

void njCnkDrawObject(NJS_CNK_OBJECT *object)
{
    njSetChunkLightQueue();
    njGetkmPointer();
    prefetch(object);
    _njCnkDrawObject(object);
    njSetkmPointer();
    njResetChunkLightQueue();
}

/* transform each vertex chunk of list into vertices, and return the last
 * chunk's header */
Int njCnkNormalVlist(Sint16 *list, NJS_CNK_VERTEX_BUF *vertices)
{
    register Int header;
    register Int offset;
    register Int count;
    /* @bug njCnkNormalVlist returns last_header uninitialized for a list
     * without chunks */
    register Int last_header;
    register Int size;
    register NJS_CNK_VERTEX_BUF *dest;
    register Int clipped;

#ifdef NONMATCHING
    last_header = NJD_CE;
#endif
    while ((header = *list++) != NJD_CE) {
        last_header = header;
        size = (Uint16)*list++;
        offset = *list++;
        count = *list++;
        if (!offset) {
            clip_count = 0;
        }
        args.count = count;
        args.data = list;
        dest = vertices + offset;
        args.destination = dest;
        args.queue = SQ_ADDRESS(dest);
        QACR0 = QACR1 = SQ_AREA(dest);
        args.scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
        args.scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
        args.cx = _nj_screen_.cx;
        args.cy = _nj_screen_.cy;
        _nj_calc_vertex_ += count;
        clipped = _njCnkVertexFunc[(last_header & 0xff) - NJD_VERTOFF](&args);
        clip_count += clipped;
        /* size counts the chunk's 32-bit words after its header and size.
         * list has passed the first of them, offset and count */
        list += size * 2 - 2;
    }
    return last_header;
}

/* draw a strip chunk by the row of table that header, the strip's flags,
 * selects. the row's color mode goes to Kamui. an njStart function opens the
 * list that header and type select. the row's draw for type then sends the
 * strip.
 *
 * a D8 strip is lit when vertex_header is at least NJD_CV_VN or is
 * NJD_CV_VN_SH. header must also have neither IGNORE_LIGHT nor FLAT_SHADE. the
 * test reads vertex_header whole and sign-extended. a set bit among bits 8 to
 * 14 passes it whatever the format. a set bit 15 fails it */
#define DRAW_STRIPS(table)                                                     \
    switch (type) {                                                            \
    case NJD_CS_UVN:                                                           \
    case NJD_CS_UVH:                                                           \
    case NJD_CS_UVN_VN:                                                        \
    case NJD_CS_UVH_VN:                                                        \
    case NJD_CS_UVN_D8:                                                        \
    case NJD_CS_UVH_D8:                                                        \
        njSetkmColorMode(table[header].uv_color);                              \
        if (header & USE_ALPHA) {                                              \
            sq = njStartVertexTexTrans();                                      \
        } else {                                                               \
            sq = njStartVertexTexOpaque();                                     \
        }                                                                      \
        break;                                                                 \
    case NJD_CS:                                                               \
    case NJD_CS_VN:                                                            \
    case NJD_CS_D8:                                                            \
        njSetkmColorMode(table[header].color);                                 \
        if (header & ENV_MAP) {                                                \
            if (header & USE_ALPHA) {                                          \
                sq = njStartVertexTexTrans();                                  \
            } else {                                                           \
                sq = njStartVertexTexOpaque();                                 \
            }                                                                  \
        } else {                                                               \
            if (header & USE_ALPHA) {                                          \
                sq = njStartVertexNonTexTrans();                               \
            } else {                                                           \
                sq = njStartVertexNonTexOpaque();                              \
            }                                                                  \
        }                                                                      \
        break;                                                                 \
    }                                                                          \
    switch (type) {                                                            \
    case NJD_CS_UVN:                                                           \
    case NJD_CS_UVH:                                                           \
        uv = type == NJD_CS_UVN ? 1.0F / 256 : 1.0F / 1024;                    \
        sq = table[header].uv(list, vertices, count, sq, uv);                  \
        break;                                                                 \
    case NJD_CS:                                                               \
        sq = table[header].plain(list, vertices, count, sq);                   \
        break;                                                                 \
    case NJD_CS_UVN_VN:                                                        \
    case NJD_CS_UVH_VN:                                                        \
        uv = type == NJD_CS_UVN_VN ? 1.0F / 256 : 1.0F / 1024;                 \
        sq = table[header].uv_normal(list, vertices, count, sq, uv);           \
        break;                                                                 \
    case NJD_CS_VN:                                                            \
        sq = table[header].normal(list, vertices, count, sq);                  \
        break;                                                                 \
    case NJD_CS_UVN_D8:                                                        \
    case NJD_CS_UVH_D8:                                                        \
        uv = type == NJD_CS_UVN_D8 ? 1.0F / 256 : 1.0F / 1024;                 \
        if ((vertex_header >= NJD_CV_VN || vertex_header == NJD_CV_VN_SH) &&   \
            !(header & IGNORE_LIGHT) && !(header & FLAT_SHADE)) {              \
            sq = table[header].uv_colored(list, vertices, count, sq, uv, 1);   \
        } else {                                                               \
            sq = table[header].uv_colored(list, vertices, count, sq, uv, 0);   \
        }                                                                      \
        break;                                                                 \
    case NJD_CS_D8:                                                            \
        if ((vertex_header >= NJD_CV_VN || vertex_header == NJD_CV_VN_SH) &&   \
            !(header & IGNORE_LIGHT) && !(header & FLAT_SHADE)) {              \
            sq = table[header].colored(list, vertices, count, sq, 1);          \
        } else {                                                               \
            sq = table[header].colored(list, vertices, count, sq, 0);          \
        }                                                                      \
        break;                                                                 \
    }

#define GRAYSCALE(color)                                                       \
    (color).r = (color).g = (color).b =                                        \
        (color).r * 0.30F + (color).g * 0.59F + (color).b * 0.11F

void njCnkNormalPlist(Sint16 *list, Int vertex_header, Int clipped,
                      NJS_CNK_VERTEX_BUF *vertices)
{
    register Sint16 header;
    NJS_CNK_VERTEX_BUF *first;
    register Sint16 type;
    register Sint16 cache;
    register Int size;
    register Int count;
    register Float uv;
    register Uint32 *sq;

    while ((header = *list++) != NJD_CE) {
        type = header & 0xff;
        if (type < NJD_TINYOFF) {
            switch (type) {
            case NJD_CB_BA:
                njSetkmCnkBlendMode(header);
                break;
            case NJD_CB_DA:
                break;
            case NJD_CB_EXP:
                break;
            case NJD_CB_CP:
                cache = (header >> 8) & 0xff;
                _nj_cnk_polygon_cache_tbl_[cache] = list;
                return;
            case NJD_CB_DP:
                cache = (header >> 8) & 0xff;
                /* @bug njCnkSimplePlist reads vertices as 32-byte
                 * NJS_CNK_SIMPLE_BUF records, but these are the 64-byte
                 * NJS_CNK_VERTEX_BUF records njCnkNormalVlist writes */
                njCnkSimplePlist(_nj_cnk_polygon_cache_tbl_[cache], clipped,
                                 (NJS_CNK_SIMPLE_BUF *)vertices);
                break;
            }
        } else if (type < NJD_MATOFF) {
            njSetkmCnkTextureNum(header, *list++);
        } else if (type < NJD_STRIPOFF) {
            size = *list++;
            njCnkSetMaterial(
                header, (Uint32 *)list, &_nj_light_material_.diffuse,
                &_nj_light_material_.ambient, &_nj_light_material_.specular);
            list += size;
            prefetch(list);
            _nj_light_material_.exponent =
                _nj_light_material_.specular.a * 255.0F;
            /* list[3], a Sint16 of the chunks after the material, is read as a
             * vertex index */
            first = vertices + list[3];
            if (first->vtype == VTYPE_NORMAL_INTENSITY) {
                GRAYSCALE(_nj_light_material_.ambient);
                GRAYSCALE(_nj_light_material_.diffuse);
                GRAYSCALE(_nj_light_material_.specular);
            }
            njCalcChunkLightMaterials();
        } else {
            size = (Uint16)*list++;
            count = *list++;
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CNK_CONSTANT_ATTR) {
                header &= _nj_constant_attr_and_;
                header |= _nj_constant_attr_or_;
            }
            /* the flags index the strip tables, whose 128 rows take flag bits
             * 0 to 6. header is signed, so bit 7 must stay clear after
             * _nj_constant_attr_and_ and _nj_constant_attr_or_ */
            header >>= 8;
            njCheckChunkLightMaterials(header);
            sq = NULL;
            if (_nj_depth_enable_) {
                header |= USE_ALPHA;
            }
            if (!clipped) {
                DRAW_STRIPS(_njCnkFunction);
            } else {
                DRAW_STRIPS(_njCnkFunctionClip);
            }
            list += size - 1;
            prefetch(list);
            if (sq) {
                njEndVertex(sq);
            }
        }
    }
}
