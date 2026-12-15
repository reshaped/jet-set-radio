#include <assert.h>
#include <string.h>
#include "enemy/helicopter/effect.h"
#include "draw/sprites.h"
#include "stages/draw.h"
#include "task/draw.h"

typedef struct {
    Vec3 position;
    float u, v;
    unsigned color;
} TrailVertex;

/* the draw makes a quad on each of its two strips for each gap between the
 * trail's points */
#define SEGMENTS (2 * (HELICOPTER_TRAIL_SAMPLES - 1))

Camera current_camera;
Vec3 helicopter_effect_corners[8];
static HelicopterEffect effect;
static TextureList ring_textures;
enum { PARENT_MATRIX, CALLER_MATRIX, UNIT_MATRIX };
static int matrices[3];
static int depth, segments, started, ended, bound;
static int texture, blend, clamp;
static const struct {
    float red, green, blue;
    unsigned rgb;
} light[] = {{0.25F, 0.50F, 0.75F, 0x3f7fbf},
             {0, 0, 0, 0},
             {1, 1, 1, 0xffffff},
             {1, 0, 0, 0xff0000},
             {0, 1, 0, 0x00ff00},
             {0, 0, 1, 0x0000ff}};
static int palette, angle, rotation;
static Vec3 transformed[8];

void get_stage_light_color(float *r, float *g, float *b)
{
    *r = light[palette].red;
    *g = light[palette].green;
    *b = light[palette].blue;
}
/* 0x8000 is ANGLE_HALF_TURN */
void aim_toward_vector(Angles *angles, Vec3 *delta, int limit)
{
    assert(delta == &current_camera.direction && limit == 0x8000);
    angles->y = angle;
}
int njPushMatrixEx(void)
{
    assert(depth < 2);
    matrices[depth + 1] = matrices[depth];
    depth++;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth > 0);
    depth--;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(!m);
    matrices[depth] = UNIT_MATRIX;
}
void rotate_y(int y)
{
    assert(y == angle && depth == 2 && matrices[depth] == UNIT_MATRIX);
    rotation = y;
}
/* a yaw of 0x4000 turns each corner a quarter turn about y */
void transform_points(Vec3 *from, Vec3 *to, unsigned count)
{
    assert(count == 8 && from == helicopter_effect_corners);
    assert(rotation == angle && depth == 2);
    for (unsigned i = 0; i < count; ++i) {
        to[i] = angle ? (Vec3){from[i].z, from[i].y, -from[i].x} : from[i];
        transformed[i] = to[i];
    }
}
void njControl3D(unsigned flags)
{
    assert(!flags);
}
int njSetTexture(TextureList *t)
{
    assert(t == &ring_textures && !bound && !started);
    bound = 1;
    return 0;
}
int njSetTextureNum(unsigned n)
{
    assert(n == 0);
    texture = n;
    return 0;
}
void njColorBlendingMode(int dst, int mode)
{
    assert(!dst && mode == 1);
    blend = mode;
}
void njTextureClampMode(int mode)
{
    assert(mode == 2);
    clamp = mode;
}
void njAddVector(Vec3 *dst, Vec3 *src)
{
    dst->x += src->x;
    dst->y += src->y;
    dst->z += src->z;
}
void njSubVector(Vec3 *dst, Vec3 *src)
{
    dst->x -= src->x;
    dst->y -= src->y;
    dst->z -= src->z;
}
void njMemCopy(void *dst, const void *src, int len)
{
    assert(len == 12);
    memcpy(dst, src, len);
}
void njDrawTexture3DExStart(unsigned flags)
{
    assert(flags == 1 && !started && bound);
    assert(texture == 0 && blend == 1 && clamp == 2);
    started++;
}
/* the quads alternate between the two strips. each pair reaches one tick
 * further back through the trail. u advances 1/8 per tick and wraps at 1.
 * the older half fades. each tick k from 15 to a vertex's distance ANDs its
 * alpha with (29 - k) * 16 */
void njDrawTexture3DExSetData(TrailVertex *vertices, int count)
{
    assert(count == 4 && started && !ended && segments < SEGMENTS);
    int strip = segments % 2;
    int step = segments / 2;
    float u = effect.scroll + step * 0.125F;
    u -= (int)u;
    for (int i = 0; i < 4; i++) {
        int distance = step + i / 2;
        int corner = 2 * strip + i % 2;
        int index = (HELICOPTER_TRAIL_SAMPLES + effect.index - distance) %
                    HELICOPTER_TRAIL_SAMPLES;
        unsigned alpha = 255;
        for (int k = 15; k <= distance; k++) {
            alpha &= (29 - k) * 16;
        }
        assert(vertices[i].color == (alpha << 24 | light[palette].rgb));
        assert(vertices[i].u == u + (i / 2) * 0.125F);
        assert(vertices[i].v == i % 2);
        Vec3 near = transformed[corner], far = transformed[corner + 4];
        Vec3 origin = effect.trail[index];
        assert(vertices[i].position.x ==
               origin.x + near.x +
                   distance * (far.x - near.x) / HELICOPTER_TRAIL_SAMPLES);
        assert(vertices[i].position.y ==
               origin.y + near.y +
                   distance * (far.y - near.y) / HELICOPTER_TRAIL_SAMPLES);
        assert(vertices[i].position.z ==
               origin.z + near.z +
                   distance * (far.z - near.z) / HELICOPTER_TRAIL_SAMPLES);
    }
    segments++;
}
void njDrawTexture3DExEnd(void)
{
    assert(started && !ended && segments == SEGMENTS);
    ended++;
}
int main(void)
{
    for (int i = 0; i < HELICOPTER_TRAIL_SAMPLES; i++) {
        effect.trail[i] = (Vec3){100 * i, 300 * i, 500 * i};
    }
    for (int i = 0; i < 4; i++) {
        helicopter_effect_corners[i] = (Vec3){i, 2 * i, 3 * i};
        helicopter_effect_corners[i + 4] =
            (Vec3){i + 30 * (i + 1), 2 * i - 30, 3 * i};
    }
    int cases = 0;
    effect.ring_textures = &ring_textures;
    for (palette = 0; palette < (int)(sizeof(light) / sizeof(light[0]));
         ++palette) {
        for (angle = 0; angle <= 0x4000; angle += 0x4000) {
            for (effect.index = 0; effect.index < HELICOPTER_TRAIL_SAMPLES;
                 effect.index++) {
                for (int j = 0; j < 17; ++j) {
                    effect.scroll = j * 0.0625F;
                    HelicopterEffect before;
                    memcpy(&before, &effect, sizeof(effect));
                    matrices[0] = PARENT_MATRIX;
                    matrices[1] = CALLER_MATRIX;
                    depth = 1;
                    rotation = -1;
                    segments = started = ended = bound = 0;
                    texture = blend = clamp = -1;
                    draw_helicopter_trail(&effect);
                    ++cases;
                    assert(!memcmp(&before, &effect, sizeof(effect)));
                    assert(depth == 1 && ended);
                    assert(matrices[depth] == PARENT_MATRIX);
                }
            }
        }
    }
    assert(cases == 6120);
    return 0;
}
