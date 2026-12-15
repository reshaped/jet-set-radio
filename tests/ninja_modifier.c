#include <assert.h>
#include <string.h>

/* include the modifier writers with their store queue writes aimed at
 * ordinary memory. the njCnkModVertex stub projects nothing, so points
 * stands for the projected vertices */
#define MACHINE_H
#include "ninja/njcnkmodel.h"
#undef SQ_AREA
#undef SQ_ADDRESS
#undef QACR0
#undef QACR1
static Uint32 qacr[2];
#define SQ_AREA(p) 0
#define SQ_ADDRESS(p) (p)
#define QACR0 qacr[0]
#define QACR1 qacr[1]
#define prefetch(p) ((void)0)
#define DREAMCAST
#include "ninja/njCnkModifier.c"
#include "ninja/njCnkModPolygon.c"

/* njCnkModPolygon writes each face in 16 words. njEndModifier's header
 * takes 8 */
enum { POINTS = 6, FACES = 5, FACE_WORDS = 16, HEADER_WORDS = 8 };
static ModifierVertex points[POINTS + 1];
static Sint32 positions[3 * POINTS + 3] = {
    [0] = ((3 * POINTS + 1) << 16) | NJD_CV,
    [1] = POINTS << 16,
    [3 * POINTS + 2] = NJD_CE,
};
/* clang-format off */
static Sint16 polygons[] = {
    NJD_CO_P3, 3 * FACES + 2, FACES,
    0, 1, 2,
    0, 1, 3,
    0, 3, 4,
    2, 1, 0,
    1, 0, 2,
    0, NJD_CE,
};
/* clang-format on */
static NJS_CNK_MODEL model = {.vlist = positions, .plist = polygons};
static Uint32 packets[2][FACES * FACE_WORDS + HEADER_WORDS];
static int passes, expected_faces, endings;

NJS_SCREEN _nj_screen_ = {500, 640, 480, 320, 240};
NJS_VERTEX_BUF *_nj_vertex_buf_ = (NJS_VERTEX_BUF *)points;
Uint32 _nj_control_3d_flag_ = NJD_CONTROL_3D_TRANS_MODIFIER;
Float _nj_scr_aspect_x_ = 1, _nj_scr_aspect_y_ = 1;
Int _nj_calc_vertex_, _nj_draw_polygon_, _nj_calc_polygon_;

static int box_tests, box_visible;

int scenery_modifier_visible(const int *vertices, float scale_x, float scale_y)
{
    assert(vertices == positions);
    assert(scale_x == 375 && scale_y == 500);
    ++box_tests;
    return box_visible;
}

Int njCnkModVertex(ChunkVertexArgs *params)
{
    assert(params->count == POINTS);
    return 0;
}

void *njStartModifier(void)
{
    assert(!passes && expected_faces);
    return packets[0];
}

void *njStartTransModifier(void)
{
    assert(passes == 1);
    return packets[1];
}

void *njEndModifier(Uint32 *out)
{
    assert(out == packets[passes] + (expected_faces - 1) * FACE_WORDS);
    ++endings;
    return out + HEADER_WORDS;
}

void njEndVertex(Uint32 *out)
{
    assert(out == packets[passes] + expected_faces * FACE_WORDS + HEADER_WORDS);
    ++passes;
}

static void draw(int faces)
{
    Sint16 saved[sizeof polygons / sizeof *polygons];
    memcpy(saved, polygons, sizeof polygons);
    memset(packets, 0, sizeof packets);
    expected_faces = faces;
    passes = endings = 0;
    njCnkModDrawModel(&model);
    assert(passes == (!faces ? 0 : _nj_control_3d_flag_ ? 2 : 1));
    assert(endings == passes);
    assert(!memcmp(saved, polygons, sizeof polygons));
    if (passes == 2) {
        assert(!memcmp(packets[0], packets[1], sizeof packets[0]));
    }
}

static void check_face(int slot, int original)
{
    Uint32 *packet = packets[0] + slot * FACE_WORDS;
    if (slot == expected_faces - 1) {
        packet += HEADER_WORDS;
    }
    assert(*packet == KM_VERTEXPARAM_ENDOFSTRIP);
    for (int i = 0; i < 3; i++) {
        int index = polygons[3 + 3 * original + i];
        assert(!memcmp(packet + 1 + 3 * i, &points[index], 3 * sizeof(Float)));
    }
}

static void check_scenery(NJS_CNK_OBJECT *object, int boxed, int drawn)
{
    box_tests = passes = endings = _nj_calc_vertex_ = 0;
    expected_faces = drawn ? FACES : 0;
    njCnkModDrawScenery(object);
    assert(box_tests == boxed && _nj_calc_vertex_ == drawn * POINTS);
    assert(passes == drawn * 2 && endings == passes);
}

int main(void)
{
    NJS_CNK_OBJECT object = {.model = &model,
                             .evalflags = UNIT_TRANSFORM | NJD_EVAL_BREAK};
    Sint16 empty[] = {NJD_CO_P3, 2, 0, 0, NJD_CE};
    model.plist = empty;
    _nj_control_3d_flag_ = 0;
    draw(0);
    /* an empty list writes nothing, even when its count skips a Sint16 after
     * each triangle's indices */
    empty[2] = 1 << SKIP_SHIFT;
    draw(0);
    _nj_control_3d_flag_ = NJD_CONTROL_3D_TRANS_MODIFIER;
    draw(0);
    model.plist = polygons;
    _nj_calc_vertex_ = 0;
    draw(FACES);
    assert(!box_tests && _nj_calc_vertex_ == POINTS);

    /* njCnkModDrawScenery asks scenery_modifier_visible only for a lone,
     * untransformed node on the main screen. other nodes and screens draw
     * without asking */
    _nj_scr_aspect_x_ = 0.75F;
    check_scenery(&object, 1, 0);
    box_visible = 1;
    check_scenery(&object, 1, 1);
    _nj_scr_aspect_x_ = 1;
    _nj_screen_.cx = 128;
    check_scenery(&object, 0, 1);
    _nj_screen_.cx = 320;
    object.evalflags &= ~NJD_EVAL_UNIT_POS;
    check_scenery(&object, 0, 1);

    ModifierVertex outside[] = {
        {-2, 100, 1, 1}, {642, 100, 1, 1}, {320, -2, 1, 1}, {320, 482, 1, 1}};
    /* with every vertex past the same edge, the model writes no faces */
    for (int edge = 0; edge < 4; ++edge) {
        for (int i = 0; i < POINTS; ++i) {
            points[i] = outside[edge];
            points[i].ooz = i + 1;
        }
        draw(0);
    }
    /* visible_faces filters only with NJD_CONTROL_3D_TRANS_MODIFIER set and
     * on the main screen. it takes only a vertex chunk at offset 0 and an
     * unflagged triangle list. breaking any of these draws every face */
    _nj_control_3d_flag_ = 0;
    draw(FACES);
    _nj_control_3d_flag_ = NJD_CONTROL_3D_TRANS_MODIFIER;
    _nj_screen_.cx = 128;
    draw(FACES);
    _nj_screen_.cx = 320;
    positions[1] |= 1;
    draw(FACES);
    positions[1] &= ~1;
    polygons[0] |= 0x100;
    draw(FACES);
    polygons[0] = NJD_CO_P3;

    /* visible_faces drops face 0, whose vertices all lie past the bottom edge.
     * faces 1 and 2 reach past different edges and stay. the last two faces
     * always stay, because njCnkModPolygon writes njEndModifier's header
     * between them */
    points[3] = outside[2];
    points[4] = outside[0];
    draw(4);
    check_face(0, 1);
    check_face(1, 2);
    check_face(2, 3);
    check_face(3, 4);
    /* vertex 5 on the bottom edge counts as inside, so the model isn't culled
     * whole. faces 0 to 2 lie past the bottom and drop */
    points[3] = points[4] = outside[3];
    points[5].y = 481;
    draw(2);
    check_face(0, 3);
    check_face(1, 4);

    /* vertex 0 counts as inside on an edge, at 2^15 and up, as NaN and behind
     * the eye. each case keeps every face */
    points[0].y = 481;
    draw(FACES);
    points[0].y = 1e10F;
    draw(FACES);
    Uint32 nan_bits = F32_EXP_MASK | F32_FRAC_MASK;
    memcpy(&points[0].x, &nan_bits, sizeof(nan_bits));
    points[0].y = 500;
    draw(FACES);
    points[0].x = 100;
    points[0].z = -1;
    draw(FACES);

    /* an index past the vertices, more than MAX_POINTS vertices or more than
     * MAX_FACES faces leaves the list unfiltered. visible_faces returns the
     * count it was given and leaves indices alone */
    Sint16 *indices = polygons + 3;
    polygons[3] = -1;
    assert(visible_faces(&model, points, POINTS, &indices, FACES) == FACES);
    assert(visible_faces(&model, points, MAX_POINTS + 1, &indices, FACES) ==
           FACES);
    assert(visible_faces(&model, points, POINTS, &indices, MAX_FACES + 1) ==
           MAX_FACES + 1);
    assert(indices == polygons + 3);
    return 0;
}

Int njCnkModelClip(NJS_CNK_MODEL *m)
{
    return 0;
}
Bool njPushMatrixEx(void)
{
    return 1;
}
Bool njPopMatrixEx(void)
{
    return 1;
}
void njTranslateEx(NJS_VECTOR *v)
{
}
void njRotateEx(Angle *ang, Sint32 order)
{
}
void njScaleEx(NJS_VECTOR *v)
{
}
void njGetkmPointer(void)
{
}
void njSetkmPointer(void)
{
}
