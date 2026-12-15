#include "timing.h"
#include "draw/sprites.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/aim.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "enemy/helicopter/effect.h"
#include "system/member_offset.h"
#include "stages/draw.h"
#include "task/draw.h"
#include "draw/trail.h"
#include "draw/chunk_light.h"

/* &(e)->trail[i], spelled in bytes */
#define TRAIL(e, i)                                                            \
    ((Vec3 *)((char *)(e) + (((i) << 1) + (unsigned)(i)) * sizeof(float) +     \
              MEMBER_OFFSET(HelicopterEffect, trail)))

/* step offset toward the trail's width at its oldest sample. then place
 * a's older edge at trail[index] plus offset[0] and offset[1]. place b's at
 * trail[index] plus offset[2] and offset[3] */
#define PLACE_OLDER_EDGE(p1, p2, p3)                                           \
    njSubVector(&offset[0], &corners[0]);                                      \
    njSubVector(p1, &corners[1]);                                              \
    njSubVector(p2, &corners[2]);                                              \
    njSubVector(p3, &corners[3]);                                              \
    source = TRAIL(e, index);                                                  \
    njMemCopy(a2 = &a[2].position, source, sizeof(Vec3));                      \
    njMemCopy(a3 = &a[3].position, source, sizeof(Vec3));                      \
    njMemCopy(b2 = &b[2].position, source, sizeof(Vec3));                      \
    njMemCopy(b3 = &b[3].position, source, sizeof(Vec3));                      \
    njAddVector(a2, &offset[0]);                                               \
    njAddVector(a3, p1);                                                       \
    njAddVector(b2, p2);                                                       \
    njAddVector(b3, p3);                                                       \
    b[3].u = a[3].u = b[2].u = a[2].u = u

/* make the older edges the next segment's newer ones, and step index to
 * the next older sample. u wraps from 1 to 0 at a newer edge */
#define NEXT_SEGMENT()                                                         \
    a[0] = a[2];                                                               \
    a[1] = a[3];                                                               \
    b[0] = b[2];                                                               \
    b[1] = b[3];                                                               \
    if (u >= 1) {                                                              \
        u -= 1;                                                                \
        b[1].u = a[1].u = b[0].u = a[0].u = u;                                 \
    }                                                                          \
    if (--index < 0)                                                           \
        index = HELICOPTER_TRAIL_SAMPLES - 1;                                  \
    u += HELICOPTER_TRAIL_U_STEP

/* the first fading segment's older edge takes FIRST_FADE_ALPHA, in a
 * color's top byte. each later segment's is FADE_ALPHA_STEP less */
#define FIRST_FADE_ALPHA 0xe0000000
#define FADE_ALPHA_STEP 0x10000000

#ifdef __MWERKS__
#pragma opt_propagation off
#pragma optimize_for_size off
#endif
void draw_helicopter_trail(HelicopterEffect *e)
{
    Vec3 *source;
    Vec3 offset[4];
    Vec3 corners[8];
    Angles rotation;
    /* the two ribbons' quads. entries 0 and 1 are a segment's newer edge,
     * and 2 and 3 its older one */
    TrailVertex a[4], b[4];
    float red, green, blue;
    int i;
    int index = e->index;
    unsigned color;
    float u;
    Vec3 *o1, *o2, *o3;
    Vec3 *b3;
    Vec3 *b2;
    Vec3 *a3;
    Vec3 *a2;

    get_stage_light_color(&red, &green, &blue);
    red *= 255;
    green *= 255;
    blue *= 255;
    color = (unsigned)red;
    color = (color << 8) + green;
    color = (color << 8) + blue;
    color |= 0xff000000;
    a[0].color = b[0].color = a[1].color = b[1].color = a[2].color =
        b[2].color = a[3].color = b[3].color = color;
    a[0].v = b[0].v = 0;
    a[1].v = b[1].v = 1;
    a[2].v = b[2].v = 0;
    b[3].v = a[3].v = 1;

    aim_toward_vector(&rotation, &current_camera.direction, ANGLE_HALF_TURN);
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_y(rotation.y);
    transform_points(helicopter_effect_corners, corners, 8);
    njPopMatrixEx();
    njPopMatrixEx();
    njPushMatrixEx();
    njControl3D(0);
    njSetTexture(e->ring_textures);
    njSetTextureNum(0);
    njColorBlendingMode(NJD_SOURCE_COLOR, 1);
    njTextureClampMode(2);

    njMemCopy(a2 = &a[2].position, TRAIL(e, index), sizeof(Vec3));
    njMemCopy(a3 = &a[3].position, source = TRAIL(e, index), sizeof(Vec3));
    njMemCopy(b2 = &b[2].position, source, sizeof(Vec3));
    njMemCopy(b3 = &b[3].position, source, sizeof(Vec3));
    njAddVector(a2, &corners[0]);
    njAddVector(a3, &corners[1]);
    njAddVector(b2, &corners[2]);
    njAddVector(b3, &corners[3]);
    a[2].u = e->scroll;
    a[3].u = e->scroll;
    b[2].u = e->scroll;
    b[3].u = e->scroll;
    u = e->scroll;

    /* offset starts at corners 0 to 3. those corners then become the step
     * offset takes each segment toward corners 4 to 7. the step is
     * 1 / HELICOPTER_TRAIL_SAMPLES of the way */
    offset[0] = corners[0];
    offset[1] = corners[1];
    offset[2] = corners[2];
    offset[3] = corners[3];
    njSubVector(&corners[0], &corners[4]);
    njSubVector(&corners[1], &corners[5]);
    njSubVector(&corners[2], &corners[6]);
    njSubVector(&corners[3], &corners[7]);
    corners[0].x *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[0].y *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[0].z *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[1].x *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[1].y *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[1].z *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[2].x *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[2].y *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[2].z *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[3].x *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[3].y *= 1.0F / HELICOPTER_TRAIL_SAMPLES;
    corners[3].z *= 1.0F / HELICOPTER_TRAIL_SAMPLES;

    njDrawTexture3DExStart(1);
    /* HELICOPTER_TRAIL_SAMPLES - 1 segments join the samples: these first,
     * and the 15 below */
    i = 0;
    if (i < HELICOPTER_TRAIL_SAMPLES - 16) {
        /* o1 to o3 are &offset[1] to &offset[3], which the loop below passes
         * directly. these spellings build the original's code */
        o1 = &offset[1];
        o2 = &offset[2];
        o3 = &offset[3];
        do {
            NEXT_SEGMENT();
            PLACE_OLDER_EDGE(o1, o2, o3);
            njDrawTexture3DExSetData(a, 4);
            njDrawTexture3DExSetData(b, 4);
        } while (++i < HELICOPTER_TRAIL_SAMPLES - 16);
    }

    /* the oldest 15 segments fade out. their older edges' alpha falls from
     * 0xe0 to 0, by 0x10 a segment */
    i = 14;
    if (i >= 0) {
        unsigned fade = FIRST_FADE_ALPHA;
        do {
            NEXT_SEGMENT();
            color = fade | 0xffffff;
            PLACE_OLDER_EDGE(&offset[1], &offset[2], &offset[3]);
            a[2].color &= color;
            b[2].color &= color;
            a[3].color &= color;
            b[3].color &= color;
            njDrawTexture3DExSetData(a, 4);
            njDrawTexture3DExSetData(b, 4);
            fade -= FADE_ALPHA_STEP;
            --i;
        } while (i >= 0);
    }
    njDrawTexture3DExEnd();
    njPopMatrixEx();
    njPushMatrixEx();
}
