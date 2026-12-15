/* Kamui's background plane: the packet Kamui starts with, and the writers of
 * the packet. each vertex type from 0 to 14 has one */
#include <kamui.h>
#include <sg_xpt.h>

/* background_skip's fields. kmiFinalizeRender copies them, in place, into the
 * plane's tag. the skip count is the words each vertex holds after x, y and z.
 * no writer sets SHADOW or CACHE_BYPASS */
#define SKIP_SHIFT 24
#define SKIP_MASK 7 /* the count's three bits, before the shift */
#define SHADOW 0x08000000
#define CACHE_BYPASS 0x10000000

/* the plane's packet: the ISP, TSP and texture words, then three vertices.
 * each is x, y and z, any UVs, a base color and any offset color */
#define PACKET kmiDeviceExtension.background_packet

#define FLOAT_WORD(f) (*(KMDWORD *)&(f))

/* a color's four floats, each from 0 to 1, as the bytes of a word, alpha
 * highest. each byte is 255 times its float, truncated, and none is masked. the
 * alpha is shifted as unsigned, since it reaches the sign bit */
#define PACK_ARGB(alpha, red, green, blue)                                     \
    ((KMDWORD)(KMINT32)((alpha) * 255.0F) << 24 |                              \
     (KMINT32)((red) * 255.0F) << 16 | (KMINT32)((green) * 255.0F) << 8 |      \
     (KMINT32)((blue) * 255.0F))

#define PACK_INTENSITY(i) PACK_ARGB(i, i, i, i)

#define PUT_POSITION(next, vertex)                                             \
    PACKET[(next)++] = FLOAT_WORD((vertex)->fX);                               \
    PACKET[(next)++] = FLOAT_WORD((vertex)->fY);                               \
    PACKET[(next)++] = FLOAT_WORD((vertex)->u.fZ)

#define PUT_HEADER(next, isp, tsp, texture)                                    \
    PACKET[(next)++] = (isp);                                                  \
    PACKET[(next)++] = (tsp);                                                  \
    PACKET[(next)++] = (texture)

#define END_PACKET(next, isp, first)                                           \
    kmiDeviceExtension.background_size = (next) * 4;                           \
    background_set_skip(background_vertex_words(isp), FALSE, FALSE);           \
    kmiDeviceExtension.background_depth = FLOAT_WORD((first)->u.fZ)

KMSTATUS kmiProcessVertex_00(void *pVertex[3]);
KMSTATUS kmiProcessVertex_01(void *pVertex[3]);
KMSTATUS kmiProcessVertex_02(void *pVertex[3]);
KMSTATUS kmiProcessVertex_03(void *pVertex[3]);
KMSTATUS kmiProcessVertex_04(void *pVertex[3]);
KMSTATUS kmiProcessVertex_05(void *pVertex[3]);
KMSTATUS kmiProcessVertex_06(void *pVertex[3]);
KMSTATUS kmiProcessVertex_07(void *pVertex[3]);
KMSTATUS kmiProcessVertex_08(void *pVertex[3]);
KMSTATUS kmiProcessVertex_09(void *pVertex[3]);
KMSTATUS kmiProcessVertex_10(void *pVertex[3]);
KMSTATUS kmiProcessVertex_11(void *pVertex[3]);
KMSTATUS kmiProcessVertex_12(void *pVertex[3]);
KMSTATUS kmiProcessVertex_13(void *pVertex[3]);
KMSTATUS kmiProcessVertex_14(void *pVertex[3]);
KMSTATUS kmiProcessVertex_15(void *pVertex[3]);
KMSTATUS kmiProcessVertex_16(void *pVertex[3]);
KMSTATUS kmiProcessVertex_17(void *pVertex[3]);

static void background_set_skip(int count, KMBOOLEAN shadow, KMBOOLEAN bypass)
{
    kmiDeviceExtension.background_skip = (count & SKIP_MASK) << SKIP_SHIFT;
    if (bypass) {
        kmiDeviceExtension.background_skip |= CACHE_BYPASS;
    }
    if (shadow) {
        kmiDeviceExtension.background_skip |= SHADOW;
    }
}

/* the words a vertex holds after x, y and z under isp, its base color among
 * them. an offset color counts only with a texture, though
 * background_put_offset stores one without */
static int background_vertex_words(KMDWORD isp)
{
    int count = 1;

    if (isp & ISP_TEXTURE) {
        count++;
        if (isp & ISP_OFFSET) {
            count++;
        }
        if (!(isp & ISP_UV16)) {
            count++;
        }
    }
    return count;
}

static int background_put_offset(KMDWORD isp, int next, KMDWORD color)
{
    if (isp & ISP_OFFSET) {
        PACKET[next++] = color;
    }
    return next;
}

/* uv holds a 16-bit U above a 16-bit V, each the high half of a float's bits.
 * under ISP_UV16 the word goes in as it is. otherwise each goes in as a float,
 * with a low half of 0 */
static int background_put_uv16(KMDWORD isp, int next, KMDWORD uv)
{
    if (isp & ISP_TEXTURE) {
        if (isp & ISP_UV16) {
            PACKET[next++] = uv;
        } else {
            PACKET[next++] = uv & 0xffff0000;
            PACKET[next++] = (KMDWORD)(unsigned short)uv << 16;
        }
    }
    return next;
}

static int background_put_uv32(KMDWORD isp, int next, KMDWORD u, KMDWORD v)
{
    if (isp & ISP_TEXTURE) {
        PACKET[next++] = u;
        PACKET[next++] = v;
    }
    return next;
}

KMSTATUS kmiInitializeBackGroundPlane(void)
{
    /* the ISP word for KM_GREATER and KM_NOTEXTUREGOURAUD. the TSP word for a
     * source of KM_ONE, a destination of KM_ZERO and KM_NOFOG. their other
     * fields are 0 */
    PACKET[0] = 0x80800000;
    PACKET[1] = 0x20800000;
    PACKET[2] = 0x00000000;
    /* each vertex's x, y and z are floats' bits, and its color follows them */
    PACKET[3] = 0x40000000;
    PACKET[4] = 0x43820000;
    PACKET[5] = 0x3727c5ac;
    PACKET[6] = 0xff000000;
    PACKET[7] = 0x43160000;
    PACKET[8] = 0x40000000;
    PACKET[9] = 0x3727c5ac;
    PACKET[10] = 0xff000000;
    PACKET[11] = 0x440c0000;
    PACKET[12] = 0x43820000;
    PACKET[13] = 0x3727c5ac;
    PACKET[14] = 0xff000000;
    kmiDeviceExtension.background_depth = PACKET[5];
    kmiDeviceExtension.background_skip = 1 << SKIP_SHIFT;
    return KMSTATUS_SUCCESS;
}

/* kmiProcessVertex_00 to _14 each write the packet from three vertices of their
 * type. the packet's first three words are the ones kmSetBackGroundRenderState
 * stored. the skip count follows the ISP word alone, so that word must match
 * the type. types 0 to 2, 9 and 10 store no UVs or offset color, whatever the
 * ISP word says. an intensity becomes all four bytes of a color, alpha
 * included. no writer reads background_base_color or background_offset_color.
 * background_depth takes the first vertex's z */

KMSTATUS kmiProcessVertex_00(void *pVertex[3])
{
    PKMVERTEX0 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next = 0;

    vertex[0] = pVertex[0];
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    PACKET[next++] = vertex[0]->uBaseRGB.dwPacked;

    PUT_POSITION(next, vertex[1]);
    PACKET[next++] = vertex[1]->uBaseRGB.dwPacked;

    PUT_POSITION(next, vertex[2]);
    PACKET[next++] = vertex[2]->uBaseRGB.dwPacked;

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_01(void *pVertex[3])
{
    PKMVERTEX1 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next = 0;

    vertex[0] = pVertex[0];
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    PACKET[next++] = PACK_ARGB(vertex[0]->fBaseAlpha, vertex[0]->fBaseRed,
                               vertex[0]->fBaseGreen, vertex[0]->fBaseBlue);

    PUT_POSITION(next, vertex[1]);
    PACKET[next++] = PACK_ARGB(vertex[1]->fBaseAlpha, vertex[1]->fBaseRed,
                               vertex[1]->fBaseGreen, vertex[1]->fBaseBlue);

    PUT_POSITION(next, vertex[2]);
    PACKET[next++] = PACK_ARGB(vertex[2]->fBaseAlpha, vertex[2]->fBaseRed,
                               vertex[2]->fBaseGreen, vertex[2]->fBaseBlue);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_02(void *pVertex[3])
{
    PKMVERTEX2 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity);

    PUT_POSITION(next, vertex[1]);
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity);

    PUT_POSITION(next, vertex[2]);
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_03(void *pVertex[3])
{
    PKMVERTEX3 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[0]->fU),
                               FLOAT_WORD(vertex[0]->fV));
    PACKET[next++] = vertex[0]->uBaseRGB.dwPacked;
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB.dwPacked);

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[1]->fU),
                               FLOAT_WORD(vertex[1]->fV));
    PACKET[next++] = vertex[1]->uBaseRGB.dwPacked;
    next = background_put_offset(isp, next, vertex[1]->uOffsetRGB.dwPacked);

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[2]->fU),
                               FLOAT_WORD(vertex[2]->fV));
    PACKET[next++] = vertex[2]->uBaseRGB.dwPacked;
    next = background_put_offset(isp, next, vertex[2]->uOffsetRGB.dwPacked);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_04(void *pVertex[3])
{
    PKMVERTEX4 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next = 0;

    vertex[0] = pVertex[0];
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = vertex[0]->uBaseRGB.dwPacked;
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB.dwPacked);

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv16(isp, next, vertex[1]->dwUV);
    PACKET[next++] = vertex[1]->uBaseRGB.dwPacked;
    /* @bug the second and third vertices store the first vertex's offset
     * color */
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB.dwPacked);

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv16(isp, next, vertex[2]->dwUV);
    PACKET[next++] = vertex[2]->uBaseRGB.dwPacked;
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB.dwPacked);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_05(void *pVertex[3])
{
    PKMVERTEX5 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[0]->fU),
                               FLOAT_WORD(vertex[0]->fV));
    PACKET[next++] = PACK_ARGB(vertex[0]->fBaseAlpha, vertex[0]->fBaseRed,
                               vertex[0]->fBaseGreen, vertex[0]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[0]->fOffsetAlpha, vertex[0]->fOffsetRed,
                  vertex[0]->fOffsetGreen, vertex[0]->fOffsetBlue));

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[1]->fU),
                               FLOAT_WORD(vertex[1]->fV));
    PACKET[next++] = PACK_ARGB(vertex[1]->fBaseAlpha, vertex[1]->fBaseRed,
                               vertex[1]->fBaseGreen, vertex[1]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[1]->fOffsetAlpha, vertex[1]->fOffsetRed,
                  vertex[1]->fOffsetGreen, vertex[1]->fOffsetBlue));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[2]->fU),
                               FLOAT_WORD(vertex[2]->fV));
    PACKET[next++] = PACK_ARGB(vertex[2]->fBaseAlpha, vertex[2]->fBaseRed,
                               vertex[2]->fBaseGreen, vertex[2]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[2]->fOffsetAlpha, vertex[2]->fOffsetRed,
                  vertex[2]->fOffsetGreen, vertex[2]->fOffsetBlue));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_06(void *pVertex[3])
{
    PKMVERTEX6 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_ARGB(vertex[0]->fBaseAlpha, vertex[0]->fBaseRed,
                               vertex[0]->fBaseGreen, vertex[0]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[0]->fOffsetAlpha, vertex[0]->fOffsetRed,
                  vertex[0]->fOffsetGreen, vertex[0]->fOffsetBlue));

    PUT_POSITION(next, vertex[1]);
    /* @bug the second and third vertices store the first vertex's UVs */
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_ARGB(vertex[1]->fBaseAlpha, vertex[1]->fBaseRed,
                               vertex[1]->fBaseGreen, vertex[1]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[1]->fOffsetAlpha, vertex[1]->fOffsetRed,
                  vertex[1]->fOffsetGreen, vertex[1]->fOffsetBlue));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_ARGB(vertex[2]->fBaseAlpha, vertex[2]->fBaseRed,
                               vertex[2]->fBaseGreen, vertex[2]->fBaseBlue);
    next = background_put_offset(
        isp, next,
        PACK_ARGB(vertex[2]->fOffsetAlpha, vertex[2]->fOffsetRed,
                  vertex[2]->fOffsetGreen, vertex[2]->fOffsetBlue));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_07(void *pVertex[3])
{
    PKMVERTEX7 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[0]->fU),
                               FLOAT_WORD(vertex[0]->fV));
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[0]->fOffsetIntensity));
    /* @bug the first vertex gets one word more than the skip count allows: its
     * offset intensity, stored whatever the ISP word says. the second and third
     * vertices then lie one word past where the skip count places them */
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fOffsetIntensity);

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[1]->fU),
                               FLOAT_WORD(vertex[1]->fV));
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[1]->fOffsetIntensity));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[2]->fU),
                               FLOAT_WORD(vertex[2]->fV));
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[2]->fOffsetIntensity));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_08(void *pVertex[3])
{
    PKMVERTEX8 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[0]->fOffsetIntensity));

    PUT_POSITION(next, vertex[1]);
    /* @bug the second and third vertices store the first vertex's UVs */
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[1]->fOffsetIntensity));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV);
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[2]->fOffsetIntensity));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

/* vertex types 9 to 14 hold what follows x, y and z twice, for two volumes.
 * the packet takes the first volume's, the 0m fields */
KMSTATUS kmiProcessVertex_09(void *pVertex[3])
{
    PKMVERTEX9 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next = 0;

    vertex[0] = pVertex[0];
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    PACKET[next++] = vertex[0]->uBaseRGB0m.dwPacked;

    PUT_POSITION(next, vertex[1]);
    PACKET[next++] = vertex[1]->uBaseRGB0m.dwPacked;

    PUT_POSITION(next, vertex[2]);
    PACKET[next++] = vertex[2]->uBaseRGB0m.dwPacked;

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_10(void *pVertex[3])
{
    PKMVERTEX10 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity0m);

    PUT_POSITION(next, vertex[1]);
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity0m);

    PUT_POSITION(next, vertex[2]);
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity0m);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_11(void *pVertex[3])
{
    PKMVERTEX11 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[0]->fU0m),
                               FLOAT_WORD(vertex[0]->fV0m));
    PACKET[next++] = vertex[0]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB0m.dwPacked);

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[1]->fU0m),
                               FLOAT_WORD(vertex[1]->fV0m));
    PACKET[next++] = vertex[1]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[1]->uOffsetRGB0m.dwPacked);

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[2]->fU0m),
                               FLOAT_WORD(vertex[2]->fV0m));
    PACKET[next++] = vertex[2]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[2]->uOffsetRGB0m.dwPacked);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_12(void *pVertex[3])
{
    PKMVERTEX12 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next = 0;

    vertex[0] = pVertex[0];
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV0m);
    PACKET[next++] = vertex[0]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[0]->uOffsetRGB0m.dwPacked);

    PUT_POSITION(next, vertex[1]);
    /* @bug the second vertex stores the first vertex's UVs */
    next = background_put_uv16(isp, next, vertex[0]->dwUV0m);
    PACKET[next++] = vertex[1]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[1]->uOffsetRGB0m.dwPacked);

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv16(isp, next, vertex[2]->dwUV0m);
    PACKET[next++] = vertex[2]->uBaseRGB0m.dwPacked;
    next = background_put_offset(isp, next, vertex[2]->uOffsetRGB0m.dwPacked);

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_13(void *pVertex[3])
{
    PKMVERTEX13 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[0]->fU0m),
                               FLOAT_WORD(vertex[0]->fV0m));
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[0]->fOffsetIntensity0m));

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[1]->fU0m),
                               FLOAT_WORD(vertex[1]->fV0m));
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[1]->fOffsetIntensity0m));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv32(isp, next, FLOAT_WORD(vertex[2]->fU0m),
                               FLOAT_WORD(vertex[2]->fV0m));
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[2]->fOffsetIntensity0m));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_14(void *pVertex[3])
{
    PKMVERTEX14 vertex[3];
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD next;

    vertex[0] = pVertex[0];
    next = 0;
    vertex[1] = pVertex[1];
    vertex[2] = pVertex[2];
    isp = kmiDeviceExtension.background_isp;
    tsp = kmiDeviceExtension.background_tsp;
    texture = kmiDeviceExtension.background_texture;
    PUT_HEADER(next, isp, tsp, texture);

    PUT_POSITION(next, vertex[0]);
    next = background_put_uv16(isp, next, vertex[0]->dwUV0m);
    PACKET[next++] = PACK_INTENSITY(vertex[0]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[0]->fOffsetIntensity0m));

    PUT_POSITION(next, vertex[1]);
    next = background_put_uv16(isp, next, vertex[1]->dwUV0m);
    PACKET[next++] = PACK_INTENSITY(vertex[1]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[1]->fOffsetIntensity0m));

    PUT_POSITION(next, vertex[2]);
    next = background_put_uv16(isp, next, vertex[2]->dwUV0m);
    PACKET[next++] = PACK_INTENSITY(vertex[2]->fBaseIntensity0m);
    next = background_put_offset(isp, next,
                                 PACK_INTENSITY(vertex[2]->fOffsetIntensity0m));

    END_PACKET(next, isp, vertex[0]);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiProcessVertex_15(void *pVertex[3])
{
    return KMSTATUS_INVALID_VERTEX_TYPE;
}

KMSTATUS kmiProcessVertex_16(void *pVertex[3])
{
    return KMSTATUS_INVALID_VERTEX_TYPE;
}

KMSTATUS kmiProcessVertex_17(void *pVertex[3])
{
    return KMSTATUS_INVALID_VERTEX_TYPE;
}

KMSTATUS (*kmiBackGroundPlaneFuncs[KMI_VERTEX_TYPES])(void *pVertex[3]) = {
    kmiProcessVertex_00, kmiProcessVertex_01, kmiProcessVertex_02,
    kmiProcessVertex_03, kmiProcessVertex_04, kmiProcessVertex_05,
    kmiProcessVertex_06, kmiProcessVertex_07, kmiProcessVertex_08,
    kmiProcessVertex_09, kmiProcessVertex_10, kmiProcessVertex_11,
    kmiProcessVertex_12, kmiProcessVertex_13, kmiProcessVertex_14,
    kmiProcessVertex_15, kmiProcessVertex_16, kmiProcessVertex_17};
