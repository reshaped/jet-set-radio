/* draw_toon_object's and draw_toon_model's chunk model draw. a lit vertex
 * takes the lit color that set_chunk_light_colors sets, and a dark vertex takes
 * the dark color. both are multiplied by the material's diffuse color, which
 * alone colors a strip that ignores light. only NJD_CV and NJD_CV_VN vertex
 * chunks are read, and a model with any other draws no strips */
#include "ninja/njcnkmodel.h"

/* the colors set_chunk_light_colors unpacks, as Floats from 0 to 1 in
 * NJS_ARGB's order. chunkstrips.h comes after them because it declares
 * chunk_colors. SHC lays out bss in the order names are first declared */
static Float lit_color[4];
static Float dark_color[4];
#include "ninja/chunkstrips.h"

/* the diffuse color of the last material chunk that holds one, as
 * njCnkSetMaterial writes it. it is white before the first */
static Float diffuse[4] = {1.0F, 1.0F, 1.0F, 1.0F};
Uint32 chunk_colors[2];

extern Int _nj_cnk_clip_num_;
extern Int _nj_cnk_clip_vtx_;

/* njRgbPack, in njRgbPack.c, takes an NJS_ARGB *. that holds the same four
 * Floats: alpha, red, green and blue */
Uint32 njRgbPack(Float color[4]);
Int njCnkModelClip(NJS_CNK_MODEL *model);
void njSetkmCnkBlendMode(Uint32 attr);
Sint32 njSetkmCnkTextureNum(Uint32 attr, Uint32 n);
Int transform_lit_chunk_vertices(struct ChunkLight *light);
Int transform_chunk_vertices(struct ChunkLight *light);

void set_chunk_light_direction(Float x, Float y, Float z)
{
    chunk_light.x = x;
    chunk_light.y = y;
    chunk_light.z = z;
    chunk_light.scale_x = _nj_screen_.dist * _nj_scr_aspect_x_;
    chunk_light.scale_y = _nj_screen_.dist * _nj_scr_aspect_y_;
    chunk_light.cx = _nj_screen_.cx;
    chunk_light.cy = _nj_screen_.cy;
}

void set_chunk_light_intensity(Float intensity, Float ambient)
{
    chunk_light.intensity = -intensity;
    chunk_light.ambient = ambient;
}

void set_chunk_light_colors(Uint32 lit_argb, Uint32 dark_argb)
{
    lit_color[3] = (lit_argb & 0xff) / 255.0F;
    lit_argb >>= 8;
    lit_color[2] = (lit_argb & 0xff) / 255.0F;
    lit_argb >>= 8;
    lit_color[1] = (lit_argb & 0xff) / 255.0F;
    lit_argb >>= 8;
    lit_color[0] = (lit_argb & 0xff) / 255.0F;

    dark_color[3] = (dark_argb & 0xff) / 255.0F;
    dark_argb >>= 8;
    dark_color[2] = (dark_argb & 0xff) / 255.0F;
    dark_argb >>= 8;
    dark_color[1] = (dark_argb & 0xff) / 255.0F;
    dark_argb >>= 8;
    dark_color[0] = (dark_argb & 0xff) / 255.0F;
}

#define MODULATE(source, index)                                                \
    color[0] = diffuse[0] * (source)[0];                                       \
    color[1] = diffuse[1] * (source)[1];                                       \
    color[2] = diffuse[2] * (source)[2];                                       \
    color[3] = diffuse[3] * (source)[3];                                       \
    chunk_colors[index] = njRgbPack(color)

#define UV_SCALE (type == NJD_CS_UVN ? 1.0F / 256 : 1.0F / 1024)

#define DRAW_TEXTURE(draw, draw_clipped)                                       \
    if (header & USE_ALPHA) {                                                  \
        njSetkmColorMode(COLOR_MODE_TRANS | COLOR_MODE_TEXTURE);               \
        vertex = njStartVertexTexTrans();                                      \
    } else {                                                                   \
        njSetkmColorMode(COLOR_MODE_OPAQUE | COLOR_MODE_TEXTURE);              \
        vertex = njStartVertexTexOpaque();                                     \
    }                                                                          \
    if (clipped) {                                                             \
        sq = draw_clipped(list, vertices, count, vertex, UV_SCALE);            \
    } else {                                                                   \
        sq = draw(list, vertices, count, vertex, UV_SCALE);                    \
    }

#define DRAW_POLYGON(draw, draw_clipped)                                       \
    if (header & USE_ALPHA) {                                                  \
        njSetkmColorMode(COLOR_MODE_TRANS);                                    \
        vertex = njStartVertexNonTexTrans();                                   \
    } else {                                                                   \
        njSetkmColorMode(COLOR_MODE_OPAQUE);                                   \
        vertex = njStartVertexNonTexOpaque();                                  \
    }                                                                          \
    if (clipped) {                                                             \
        sq = draw_clipped(list, vertices, count, vertex);                      \
    } else {                                                                   \
        sq = draw(list, vertices, count, vertex);                              \
    }

void draw_chunk_plist(Sint16 *list, Int clipped, ChunkVertex *vertices)
{
    register Sint16 header, type;
    register Int size, count;
    register Uint32 *sq;
    register void *vertex;
    Float color[4];

    while ((header = *list++) != NJD_CE) {
        type = header & 0xff;
        if (type < NJD_TINYOFF) {
            switch (type) {
            case NJD_CB_BA:
                njSetkmCnkBlendMode(header);
                break;
            }
            continue;
        }
        if (type < NJD_MATOFF) {
            njSetkmCnkTextureNum(header, *list++);
            continue;
        }
        if (type < NJD_STRIPOFF) {
            size = *list++;
            njCnkSetMaterial(header, (Uint32 *)list, (NJS_ARGB *)diffuse, NULL,
                             NULL);
            list += size;
            continue;
        }

        size = (Uint16)*list++;
        count = *list++;
        if (clipped < _nj_cnk_clip_vtx_) {
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CNK_CONSTANT_ATTR) {
                header &= _nj_constant_attr_and_;
                header |= _nj_constant_attr_or_;
            }
            header = (Sint16)(header >> 8);
            sq = NULL;
            switch (type) {
            case NJD_CS_UVN:
            case NJD_CS_UVH:
                if (header & IGNORE_LIGHT) {
                    chunk_colors[1] = njRgbPack(diffuse);
                    DRAW_TEXTURE(draw_chunk_texture,
                                 draw_chunk_texture_clipped);
                } else {
                    MODULATE(lit_color, 1);
                    MODULATE(dark_color, 0);
                    DRAW_TEXTURE(draw_lit_chunk_texture,
                                 draw_lit_chunk_texture_clipped);
                }
                break;
            case NJD_CS:
                if (header & IGNORE_LIGHT) {
                    chunk_colors[1] = njRgbPack(diffuse);
                    DRAW_POLYGON(draw_chunk_polygon,
                                 draw_chunk_polygon_clipped);
                } else {
                    MODULATE(lit_color, 1);
                    MODULATE(dark_color, 0);
                    DRAW_POLYGON(draw_lit_chunk_polygon,
                                 draw_lit_chunk_polygon_clipped);
                }
                break;
            }
            if (sq) {
                njEndVertex(sq);
            }
        }
        list += size - 1;
        prefetch(list);
    }
}

Int draw_chunk_vlist(Sint16 *list, ChunkVertex *vertices)
{
    register Int type, size, offset, count, clipped;
    register ChunkVertex *dest;

    while ((type = *list++) != NJD_CE) {
        size = (Uint16)*list++;
        offset = *list++;
        count = *list++;
        if (!offset) {
            _nj_cnk_clip_num_ = 0;
            _nj_cnk_clip_vtx_ = 0;
        }
        chunk_light.count = count;
        chunk_light.data = list;
        dest = vertices + offset;
        chunk_light.destination = dest;
        chunk_light.queue = SQ_ADDRESS(dest);
        QACR0 = QACR1 = SQ_AREA(dest);
        _nj_calc_vertex_ += count;
        switch (type & 0xff) {
        case NJD_CV_VN:
            clipped = transform_lit_chunk_vertices(&chunk_light);
            break;
        case NJD_CV:
            clipped = transform_chunk_vertices(&chunk_light);
            break;
        default:
            return -1;
        }
        _nj_cnk_clip_num_ += clipped;
        _nj_cnk_clip_vtx_ += count;
        /* size counts the chunk's 32-bit words after its header and size.
         * list has passed the first of them, offset and count */
        list += size * 2 - 2;
    }
    return 0;
}

/* draw model and return 0. under NJD_CONTROL_3D_MODEL_CLIP, it draws nothing
 * for a model with r above 0 that njCnkModelClip culls. it then returns -1 */
Int draw_chunk_model(NJS_CNK_MODEL *model)
{
    register ChunkVertex *vertices;
    Sint16 *list;
    register Uint32 clipped;
    register Sint32 *vlist;

    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) && model->r > 0.0F &&
        njCnkModelClip(model)) {
        return -1;
    }
    vertices = (ChunkVertex *)_nj_vertex_buf_;
    vlist = model->vlist;
    if (vlist) {
        if (draw_chunk_vlist((Sint16 *)vlist, vertices)) {
            return 0;
        }
    }
    clipped = _nj_cnk_clip_num_;
    if ((list = model->plist) != NULL) {
        draw_chunk_plist(list, clipped, vertices);
    }
    return 0;
}

void draw_chunk_object(NJS_CNK_OBJECT *object)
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
                draw_chunk_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                draw_chunk_object(object->child);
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
                clipped = draw_chunk_model(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    draw_chunk_object(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    } while (object);
}

void draw_toon_model(NJS_CNK_MODEL *model)
{
    njGetkmPointer();
    draw_chunk_model(model);
    njSetkmPointer();
}

#ifdef NONMATCHING
/* draw_toon_model without its njGetkmPointer and njSetkmPointer. the port's
 * joint draws call them once around a skeleton's meshes */
void draw_toon_joint(void *mesh)
{
    draw_chunk_model((NJS_CNK_MODEL *)mesh);
}
#endif

void draw_toon_object(void *object)
{
    njGetkmPointer();
    prefetch(object);
    draw_chunk_object((NJS_CNK_OBJECT *)object);
    njSetkmPointer();
}
