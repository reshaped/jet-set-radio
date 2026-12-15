#include "ninja/njcnkmodel.h"
#ifdef NONMATCHING
#include <sh4zam/shz_cdefs.h>
#include "runtime/float_bits.h"
#endif
#ifdef DREAMCAST
#include <dc/render.h>
#endif

static ChunkVertexArgs args;

Int njCnkModelClip(NJS_CNK_MODEL *model);
void *njStartModifier(void);
void *njStartTransModifier(void);

#ifdef NONMATCHING
enum { MAX_POINTS = 256, MAX_FACES = 512, ALL_EDGES = 15 };

/* whether _nj_screen_ is the frame buffer's: 640 by 480, centered on 320,
 * 240. njSetScreen never sets w and h, so only the center tells a texture
 * target's screen from it */
static inline int main_screen(void)
{
    return _nj_screen_.w == 640 && _nj_screen_.h == 480 &&
           _nj_screen_.cx == 320 && _nj_screen_.cy == 240;
}

/* whether value's magnitude is at least 2^15, or value is infinite or NaN.
 * the test reads the bits, so fast math can't drop the NaN case */
static inline int extreme(Float value)
{
    Uint32 bits = SHZ_CONVERT(Uint32, value);
    return (bits & F32_ABS_MASK) >= ((F32_EXP_BIAS + 15U) << F32_EXP_SHIFT);
}

/* the screen edges v lies beyond, a bit each: x below -1, x above 641, y below
 * -1 and y above 481. a vertex with z at most 0.00001, or an extreme x or y,
 * lies beyond none. no triangle through it is dropped */
static inline Uint8 outside_edges(const ModifierVertex *v)
{
    if (v->z <= 0.00001F || extreme(v->x) || extreme(v->y)) {
        return 0;
    }
    return (v->x < -1.0F) | ((v->x > 641.0F) << 1) | ((v->y < -1.0F) << 2) |
           ((v->y > 481.0F) << 3);
}

/* how many of the faces triangles at *indices to send. a triangle whose three
 * vertices lie beyond one screen edge is dropped, but for the last two.
 * *indices then points to the rest, in filtered. 0 means every vertex lies
 * beyond one edge. only a model whose lists are one NJD_CV chunk and one
 * NJD_CO_P3 chunk, without flags, is filtered. any other, or a screen
 * main_screen refuses, keeps all faces */
static Int visible_faces(NJS_CNK_MODEL *model, ModifierVertex *vertices,
                         Int count, Sint16 **indices, Int faces)
{
    static Uint8 edges[MAX_POINTS];
    /* one triangle more than MAX_FACES: njCnkModPolygon prefetches the indices
     * after the last triangle */
    static Sint16 filtered[3 * (MAX_FACES + 1)];
    Sint16 *src = *indices;
    if (count < 1 || count > MAX_POINTS || faces < 2 || faces > MAX_FACES ||
        !main_screen()) {
        return faces;
    }
    if (model->vlist[0] != (((3 * count + 1) << 16) | NJD_CV) ||
        model->vlist[1] != (count << 16) ||
        model->vlist[3 * count + 2] != NJD_CE) {
        return faces;
    }
    if (src != model->plist + 3 || src[-3] != NJD_CO_P3 ||
        src[-2] != 3 * faces + 2 || src[3 * faces] != 0 ||
        src[3 * faces + 1] != NJD_CE) {
        return faces;
    }

    unsigned common = ALL_EDGES, any = 0;
    for (Int i = 0; i < count; ++i) {
        unsigned code = outside_edges(&vertices[i]);
        edges[i] = code;
        common &= code;
        any |= code;
    }
    if (!any) {
        return faces;
    }
    if (common) {
        for (Int i = 0; i < 3 * faces; ++i) {
            if ((Uint16)src[i] >= count) {
                return faces;
            }
        }
        return 0;
    }

    /* njCnkModPolygon writes njEndModifier's header between the last two
     * triangles, so both stay */
    Int kept = 0;
    for (Int i = 0; i < faces; ++i, src += 3) {
        Uint16 a = src[0], b = src[1], c = src[2];
        if (a >= count || b >= count || c >= count) {
            return faces;
        }
        if (i < faces - 2 && (edges[a] & edges[b] & edges[c])) {
            continue;
        }
        filtered[3 * kept] = a;
        filtered[3 * kept + 1] = b;
        filtered[3 * kept + 2] = c;
        ++kept;
    }
    if (kept != faces) {
        *indices = filtered;
    }
    return kept;
}
#endif

/* draw model's modifier volume and return 0. under NJD_CONTROL_3D_MODEL_CLIP,
 * it draws nothing for a model that njCnkModelClip culls. it then returns 1 */
Int _njCnkModDrawModel(NJS_CNK_MODEL *model)
{
    register ModifierVertex *vertices;
    register ModifierVertex *dest;
    register Sint16 *list;
    register Int vertex_header;
    register Sint16 header;
    register Sint16 *plist;
    register Sint16 type;
    register Int offset;
    register Int count;
    register Int clipped;
    register Int size;
    register Int faces;
    register Uint32 *sq;
#ifdef NONMATCHING
    Sint16 *original;
#endif

    vertices = (ModifierVertex *)_nj_vertex_buf_;
    list = (Sint16 *)model->vlist;
    if ((_nj_control_3d_flag_ & NJD_CONTROL_3D_MODEL_CLIP) &&
        njCnkModelClip(model)) {
        return 1;
    }
    /* the model's first vertex chunk, whose size goes unread. no later vertex
     * chunk is read, and only an NJD_CV chunk without flags draws */
    vertex_header = *list++;
    list++;
    offset = *list++;
    count = *list++;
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
    switch (vertex_header) {
    case NJD_CV:
        clipped = njCnkModVertex(&args);
        if (clipped >= count) {
            return 0;
        }
        plist = model->plist;
        while ((header = *plist++) != NJD_CE) {
            type = header & 0xff;
            if (type < NJD_MATOFF) {
                continue;
            }
            if (type < NJD_VOLOFF) {
                size = *plist++;
                plist += size;
            } else {
                size = *plist++;
                faces = *plist++;
                switch (type) {
                case NJD_CO_P3:
#ifdef NONMATCHING
                    /* the low 14 bits of faces count triangles. njCnkModPolygon
                     * sends one before it tests that count, so a chunk of none
                     * is skipped */
                    if (!(faces & 0x3fff)) {
                        break;
                    }
                    original = plist;
                    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_TRANS_MODIFIER) {
                        Sint16 *indices = plist;
                        faces = visible_faces(model, vertices, count, &indices,
                                              faces);
                        if (!faces) {
                            break;
                        }
                        plist = indices;
                    }
#endif
                    sq = njStartModifier();
                    sq = njCnkModPolygon(plist, vertices, faces, sq);
                    njEndVertex(sq);
                    if (_nj_control_3d_flag_ & NJD_CONTROL_3D_TRANS_MODIFIER) {
                        sq = njStartTransModifier();
                        sq = njCnkModPolygon(plist, vertices, faces, sq);
                        njEndVertex(sq);
                    }
#ifdef NONMATCHING
                    plist = original;
#endif
                    break;
                }
                plist += size - 1;
                prefetch(plist);
            }
        }
        break;
    }
    return 0;
}

void _njCnkModDrawObject(NJS_CNK_OBJECT *object)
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
                _njCnkModDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                _njCnkModDrawObject(object->child);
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
                clipped = _njCnkModDrawModel(object->model);
            }
            if (!(flags & NJD_EVAL_BREAK)) {
                if (!(flags & NJD_EVAL_CLIP) || !clipped) {
                    _njCnkModDrawObject(object->child);
                }
            }
            njPopMatrixEx();
        }
        object = object->sibling;
    } while (object);
}

void njCnkModDrawModel(NJS_CNK_MODEL *model)
{
    njGetkmPointer();
    _njCnkModDrawModel(model);
    njSetkmPointer();
}

void njCnkModDrawObject(NJS_CNK_OBJECT *object)
{
    njGetkmPointer();
    prefetch(object);
    _njCnkModDrawObject(object);
    njSetkmPointer();
}

#if defined(DREAMCAST) && defined(NONMATCHING)
/* njCnkModDrawObject for a stage's fixed modifier volumes. a lone node with
 * evalflags UNIT_TRANSFORM | NJD_EVAL_BREAK is drawn only if its bounds can be
 * in view. on a texture target it is drawn untested. scenery_modifier_visible
 * caches the bounds by the vertex list's address until reset_scenery_bounds.
 * the list must not change before then */
void njCnkModDrawScenery(NJS_CNK_OBJECT *object)
{
    if (object->evalflags != (UNIT_TRANSFORM | NJD_EVAL_BREAK) ||
        object->sibling) {
        njCnkModDrawObject(object);
        return;
    }
    NJS_CNK_MODEL *model = object->model;
    if (!main_screen() ||
        scenery_modifier_visible((const int *)model->vlist,
                                 _nj_screen_.dist * _nj_scr_aspect_x_,
                                 _nj_screen_.dist * _nj_scr_aspect_y_)) {
        njCnkModDrawModel(model);
    }
}
#endif
