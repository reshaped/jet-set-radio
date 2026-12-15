#include <assert.h>
#include <string.h>
#include <kamui.h>
#include "ninja/chunkstrips.h"

struct ChunkLight chunk_light = {.scale_x = 1, .scale_y = 1};
Uint32 chunk_colors[2] = {0x80332211, 0xc0efddbb};

/* the words of each KMVERTEX3 the strips write to output. the test reads
 * them by index, and a vertex is VERTEX_WORDS long */
#define VERTEX_COMMAND 0
#define VERTEX_X 1
#define VERTEX_Y 2
#define VERTEX_OOZ 3
#define VERTEX_U 4
#define VERTEX_V 5
#define VERTEX_COLOR 6
#define VERTEX_WORDS 8

/* vertices 3 to 5 are lit, as main sets them. the strip's first triangle is
 * then unlit, and its last is lit. each of the two between has lit and unlit
 * corners */
static ChunkVertex vertices[6];
static Sint16 polygon_strip[] = {6, 0, 1, 2, 3, 4, 5};
static Sint16 texture_strip[] = {6, 0,  -4, 2, 1, -3, 3, 2, -2, 4,
                                 3, -1, 5,  4, 0, 6,  5, 1, 7};
static Uint32 output[20 * VERTEX_WORDS];

static float as_float(Uint32 word)
{
    float f;
    memcpy(&f, &word, sizeof(f));
    return f;
}

/* triangle 1 2 3 crosses the lit boundary, so the draw splits it. it writes
 * the lit triangle from output's vertex 3, and the unlit quad from vertex 6.
 * each begins with the point where edge 3 to 1 crosses, in its own color */
static void check_boundary(float scale)
{
    const Uint32 *light = output + 3 * VERTEX_WORDS;
    const Uint32 *dark = output + 6 * VERTEX_WORDS;
    assert(light[VERTEX_COMMAND] == KM_VERTEXPARAM_NORMAL);
    assert(light[2 * VERTEX_WORDS] == KM_VERTEXPARAM_ENDOFSTRIP);
    assert(dark[3 * VERTEX_WORDS] == KM_VERTEXPARAM_ENDOFSTRIP);
    assert(as_float(light[VERTEX_X]) == 0.5F && as_float(light[VERTEX_Y]) == 1);
    assert(as_float(light[VERTEX_OOZ]) == 0.5F);
    if (scale) {
        assert(as_float(light[VERTEX_U]) == -2 * scale &&
               as_float(light[VERTEX_V]) == 4 * scale);
    }
    assert(!memcmp(light, dark,
                   (scale ? VERTEX_COLOR : VERTEX_U) * sizeof(Uint32)));
    assert(light[VERTEX_COLOR] == chunk_colors[1] &&
           dark[VERTEX_COLOR] == chunk_colors[0]);
}

static void check_strip(Uint32 *end, int count, float scale)
{
    assert(end == output + VERTEX_WORDS * count);
    for (int i = 0; i < count; ++i) {
        Uint32 *p = output + VERTEX_WORDS * i;
        assert(p[VERTEX_COMMAND] == (i == count - 1 ? KM_VERTEXPARAM_ENDOFSTRIP
                                                    : KM_VERTEXPARAM_NORMAL));
        assert(as_float(p[VERTEX_X]) == vertices[i].sx);
        assert(as_float(p[VERTEX_Y]) == vertices[i].sy);
        assert(as_float(p[VERTEX_OOZ]) == vertices[i].ooz);
        if (scale) {
            assert(as_float(p[VERTEX_U]) == (i - 4) * scale);
            assert(as_float(p[VERTEX_V]) == (i + 2) * scale);
        }
        assert(p[VERTEX_COLOR] == chunk_colors[vertices[i].lit]);
    }
}

int main(void)
{
    const float scale = 1.0F / 256;
    for (int i = 0; i < 6; ++i) {
        ChunkVertex *v = &vertices[i];
        v->lit = i >= 3;
        v->intensity = v->lit ? 1 : -1;
        v->sx = i / 2;
        v->sy = i % 2;
        v->x = 2 * v->sx;
        v->y = 2 * v->sy;
        v->z = 2;
        v->ooz = 0.5F;
    }

    assert(draw_lit_chunk_polygon(polygon_strip, vertices, 1, output) ==
           output + 20 * VERTEX_WORDS);
    check_boundary(0);
    assert(draw_lit_chunk_texture(texture_strip, vertices, 1, output, scale) ==
           output + 20 * VERTEX_WORDS);
    check_boundary(scale);
    /* the clipped draws need every vertex beyond z 1, so they drop triangle
     * 3 4 5 */
    vertices[5].z = 1;
    assert(draw_lit_chunk_texture_clipped(texture_strip, vertices, 1, output,
                                          scale) == output + 17 * VERTEX_WORDS);
    check_boundary(scale);
    vertices[5].z = 2;

    /* with every vertex unlit, the lit draws write the strip whole in
     * chunk_colors[0]. draw_chunk_texture ignores lit and writes
     * chunk_colors[1] */
    for (int i = 0; i < 6; ++i) {
        vertices[i].lit = 0;
        vertices[i].intensity = -1;
    }
    check_strip(draw_lit_chunk_polygon(polygon_strip, vertices, 1, output), 6,
                0);
    check_strip(
        draw_lit_chunk_texture(texture_strip, vertices, 1, output, scale), 6,
        scale);
    assert(draw_chunk_texture(texture_strip, vertices, 1, output, scale) ==
           output + 6 * VERTEX_WORDS);
    assert(output[VERTEX_COLOR] == chunk_colors[1]);
    /* a negative length flips the winding, so every triangle faces away */
    polygon_strip[0] = -6;
    assert(draw_lit_chunk_polygon(polygon_strip, vertices, 1, output) ==
           output);
    polygon_strip[0] = 6;

    vertices[5].z = 1;
    check_strip(
        draw_lit_chunk_polygon_clipped(polygon_strip, vertices, 1, output), 5,
        0);
    check_strip(draw_lit_chunk_texture_clipped(texture_strip, vertices, 1,
                                               output, scale),
                5, scale);
    return 0;
}
