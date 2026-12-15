/* a box around each vertex list tested here, which every placement of its
 * mesh shares. the boxes come from the positions, as some meshes' spheres
 * leave parts of them out. a list must not change while it has a box */
#include <stdint.h>
#include <string.h>
#include <sh4zam/shz_xmtrx.h>
#include <dc/render.h>
#include "../../sdk/ninja/njcnkparams.h"
#include "scenery.h"
#ifdef DREAMCAST
#include "../../sdk/ninja/njcnkeasyvertex.h"
#include "../../sdk/ninja/njcnksimplebuf.h"
#endif

extern CnkVertexParams _nj_vertex_easy, _nj_vertex_simple;

typedef struct {
    const int *vertices;
    float low[3], high[3];
} Bounds;

enum { SLOTS = 1024, PROBES = 8 };
static Bounds boxes[SLOTS];

void reset_scenery_bounds(void)
{
    memset(boxes, 0, sizeof boxes);
}

/* return vertices' box, fit the first time bounds meets the list. it returns
 * null for a list whose PROBES slots hold other lists, and for one whose
 * chunk a box can't fit */
static const Bounds *bounds(const int *vertices)
{
    uintptr_t key = (uintptr_t)vertices;
    unsigned index = (key >> 2) ^ (key >> 12);
    for (unsigned i = 0; i < PROBES; ++i) {
        Bounds *box = &boxes[(index + i) % SLOTS];
        if (box->vertices == vertices) {
            return box;
        }
        if (box->vertices) {
            continue;
        }

        /* a box fits one chunk of positions, with or without normals and a
         * diffuse color. those are Ninja's NJD_CV, NJD_CV_D8, NJD_CV_VN and
         * NJD_CV_VN_D8. its index offset must be 0, and NJD_CE must follow */
        enum {
            XYZ = 34,
            XYZ_COLOR = 35,
            XYZ_NORMAL = 41,
            XYZ_NORMAL_COLOR = 42,
            END = 255
        };
        unsigned type = vertices[0] & 0xffff;
        unsigned size = (unsigned)vertices[0] >> 16;
        unsigned count = (unsigned)vertices[1] >> 16;
        unsigned stride;
        switch (type) {
        case XYZ:
            stride = 3;
            break;
        case XYZ_COLOR:
            stride = 4;
            break;
        case XYZ_NORMAL:
            stride = 6;
            break;
        case XYZ_NORMAL_COLOR:
            stride = 7;
            break;
        default:
            return NULL;
        }
        if (!count || (vertices[1] & 0xffff) || size != count * stride + 1 ||
            (vertices[1 + size] & 0xffff) != END) {
            return NULL;
        }

        const float *p = (const float *)(vertices + 2);
        for (int axis = 0; axis < 3; ++axis) {
            box->low[axis] = box->high[axis] = p[axis];
        }
        for (unsigned j = 1; j < count; ++j) {
            p += stride;
            for (int axis = 0; axis < 3; ++axis) {
                if (p[axis] < box->low[axis]) {
                    box->low[axis] = p[axis];
                }
                if (p[axis] > box->high[axis]) {
                    box->high[axis] = p[axis];
                }
            }
        }
        box->vertices = vertices;
        return box;
    }
    return NULL;
}

/* half a 640 by 480 screen's width and height, which place its center */
#define HALF_WIDTH 320.0F
#define HALF_HEIGHT 240.0F
/* box_visible's plane bits: BEHIND_EYE, then one for each screen edge.
 * EVERY_PLANE has all five */
#define BEHIND_EYE 1
#define EVERY_PLANE 31
/* a modifier volume's corner past this many pixels from the center counts
 * as past no screen edge */
#define EXTREME_PIXELS 32000
/* how near the eye, in depth, a corner counts as at it */
#define EYE_MARGIN 0.01F

/* return 0 when every corner of vertices' box lies past the same plane,
 * which is a screen edge or the eye's. it returns 1 otherwise. the test runs
 * before the perspective divide, so a corner behind the eye isn't mirrored.
 * scale_x and scale_y take x and y to pixels from the center, times depth */
static inline int box_visible(const int *vertices, float scale_x, float scale_y,
                              int modifier)
{
    const Bounds *b = vertices ? bounds(vertices) : NULL;
    if (!b) {
        return 1;
    }
    /* the planes every corner so far lies past */
    unsigned outside = EVERY_PLANE;
    for (int i = 0; i < 8; ++i) {
        shz_vec4_t corner = shz_vec4_init(i & 1 ? b->high[0] : b->low[0],
                                          i & 2 ? b->high[1] : b->low[1],
                                          i & 4 ? b->high[2] : b->low[2], 1);
        shz_vec4_t p = shz_xmtrx_transform_vec4(corner);
        float x = p.x * scale_x, y = p.y * scale_y;
        /* margin loosens each edge by a pixel at the corner's depth, behind the
         * eye too */
        float margin = __builtin_fabsf(p.z);
        float w = HALF_WIDTH * p.z + margin, h = HALF_HEIGHT * p.z + margin;
        unsigned mask = (p.z < -EYE_MARGIN) | (x < -w) << 1 | (x > w) << 2 |
                        (y < -h) << 3 | (y > h) << 4;
        /* a modifier volume's vertex isn't clipped near the eye. its
         * reciprocal depth is clamped instead, at a depth of 0.00001 or less.
         * this test widens that depth to EYE_MARGIN. a corner that near or
         * behind the eye, or past EXTREME_PIXELS, keeps only its BEHIND_EYE
         * bit */
        if (modifier &&
            (p.z <= EYE_MARGIN || __builtin_fabsf(x) > EXTREME_PIXELS * p.z ||
             __builtin_fabsf(y) > EXTREME_PIXELS * p.z)) {
            mask &= BEHIND_EYE;
        }
        outside &= mask;
        if (!outside) {
            return 1;
        }
    }
    return 0;
}

/* the box test knows only a screen centered at (HALF_WIDTH, HALF_HEIGHT) */
int scenery_visible(const int *vertices, int simple)
{
    const CnkVertexParams *screen =
        simple ? &_nj_vertex_simple : &_nj_vertex_easy;
    return screen->cx != HALF_WIDTH || screen->cy != HALF_HEIGHT ||
           box_visible(vertices, screen->scale_x, screen->scale_y, 0);
}

int scenery_modifier_visible(const int *vertices, float scale_x, float scale_y)
{
    return box_visible(vertices, scale_x, scale_y, 1);
}

#ifdef DREAMCAST
extern Int _nj_cnk_clip_vtx_;

/* a clip count of _nj_cnk_clip_vtx_ skips every strip, as for a mesh Ninja
 * clips whole */
void scenery_materials(short *polygons, int simple)
{
    if (simple) {
        njCnkSimplePlist(polygons, _nj_cnk_clip_vtx_, NULL);
    } else {
        njCnkEasyPlist(polygons, 0, _nj_cnk_clip_vtx_, NULL);
    }
}
#endif
