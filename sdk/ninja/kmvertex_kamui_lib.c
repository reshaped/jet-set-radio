/* Kamui's polygon headers. the global parameter, kmiGlobalWork, holds the
 * current header in the layout kmStartVertexStrip sends ahead of each strip */
#include <kamui.h>
#include <sg_xpt.h> /* NOLINT(misc-include-cleaner) */

/* the bits of the control and ISP words that kmProcessVertexRenderState keeps
 * when it stores each word back in the context */
#define PCW_KEPT 0xe78f00ff
#define ISP_KEPT 0xffd00000
/* the TSP word's filter field. kamui.h leaves it out, since njkamui.h spells it
 * as TSP_TRILINEAR | TSP_BILINEAR */
#define TSP_FILTER 0x00006000
#define TSP_FILTER_SHIFT 13

/* the blend factors, a 3-bit field each. SRC(factor) shifts a factor into the
 * TSP word's source field. DST(factor) shifts one into its destination field.
 * in the source field, BLEND_OTHER_COLOR is the destination's color. in the
 * destination field, it is the source's color */
#define BLEND_ZERO 0
#define BLEND_ONE 1
#define BLEND_OTHER_COLOR 2
#define BLEND_INV_OTHER_COLOR 3
#define BLEND_SRC_ALPHA 4
#define BLEND_INV_SRC_ALPHA 5
#define BLEND_DST_ALPHA 6
#define BLEND_INV_DST_ALPHA 7
#define SRC(factor) ((KMDWORD)(factor) << TSP_SRC_SHIFT)
#define DST(factor) ((KMDWORD)(factor) << TSP_DST_SHIFT)

/* the video register for cheap shadows, as the offset kmiWriteRegister takes.
 * its low byte holds the shadow's intensity. its SHADOW_ON bit turns cheap
 * shadows on */
#define SHADOW_SCALE 0x074
#define SHADOW_ON 0x100

/* the ListType bit of the two modifier volume lists, KM_OPAQUE_MODIFIER and
 * KM_TRANS_MODIFIER */
#define LIST_MODIFIER 1

/* the ModifierInstruction bits that mark a modifier volume's last polygon */
#define MODIFIER_LAST                                                          \
    (KM_MODIFIER_INCLUDE_LAST_POLY | KM_MODIFIER_EXCLUDE_LAST_POLY)

/* a polygon header's type, which sets the words the header holds after its
 * first four. HEADER_WORD_CASES writes them for each type up to HEADER_SPRITE.
 * a header in a modifier list, of type HEADER_MODIFIER or
 * HEADER_MODIFIER_SPRITE, takes a modifier volume's layout instead */
enum header_type {
    HEADER_PLAIN = 0,
    HEADER_INTENSITY = 1,
    HEADER_INTENSITY_OFFSET = 2,
    HEADER_TWO_VOLUMES = 3,
    HEADER_TWO_VOLUMES_INTENSITY = 4,
    HEADER_SPRITE = 16,
    HEADER_MODIFIER = 32,
    HEADER_MODIFIER_SPRITE = 255 /* a sprite in a modifier list */
};

struct header_volume {
    KMDWORD isp;
    KMDWORD tsp;
    KMDWORD texture;
    KMDWORD unk_0c;
    KMFLOAT face_alpha;
    KMFLOAT face_red;
    KMFLOAT face_green;
    KMFLOAT face_blue;
    KMFLOAT offset_alpha;
    KMFLOAT offset_red;
    KMFLOAT offset_green;
    KMFLOAT offset_blue;
};

/* a polygon header as Kamui keeps it: the control word, three words nothing
 * uses, then two volumes. a header with two volumes takes its second volume's
 * TSP and texture words and face color from volume[1]. volume[1].isp holds
 * ModifierInstruction, which a header in a modifier list sends as its
 * instruction word */
struct polygon_header {
    KMDWORD control;
    KMDWORD unk_04[3];
    struct header_volume volume[2];
};

/* the PCW_VOLUMES bit kmProcessVertexRenderState gives a polygon that a
 * modifier volume touches. it is 1, for two volumes, while cheap shadows are
 * off. kmSetCheapShadowMode makes it 0 while they are on, so that the modifier
 * volume shades the polygon's one volume */
static KMDWORD two_volumes = 1;
/* how many words kmiPutGlobalParam copies */
KMDWORD kmiGlobalNum = 0;
struct kmi_global_parameter kmiGlobalWork[1] = {
    {0xffffffff,
     0xffffffff,
     0xffffffff,
     0xffffffff,
     {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
      0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}}};
#define P HEADER_PLAIN
#define I HEADER_INTENSITY
#define IO HEADER_INTENSITY_OFFSET
#define V HEADER_TWO_VOLUMES
#define VI HEADER_TWO_VOLUMES_INTENSITY
#define M HEADER_MODIFIER
#define S HEADER_SPRITE
#define MS HEADER_MODIFIER_SPRITE
/* the header type at each index HEADER_TYPE makes of a control word. the
 * index's high three bits pick a row of eight. its low three bits pick the
 * column: twice the ColorType, plus 1 with an offset color. a sprite or a
 * header in a modifier list ignores PCW_VOLUMES, so its type fills two rows */
static enum header_type header_types[64] = {
    P,  P,  P,  P,  I,  IO, P,  P, /* a polygon */
    V,  V,  V,  V,  VI, VI, V,  V, /* a polygon with two volumes */
    M,  M,  M,  M,  M,  M,  M,  M, /* a modifier volume */
    M,  M,  M,  M,  M,  M,  M,  M,
    S,  S,  S,  S,  S,  S,  S,  S, /* a sprite */
    S,  S,  S,  S,  S,  S,  S,  S,
    MS, MS, MS, MS, MS, MS, MS, MS, /* a sprite in a modifier list */
    MS, MS, MS, MS, MS, MS, MS, MS,
};
#undef P
#undef I
#undef IO
#undef V
#undef VI
#undef M
#undef S
#undef MS
/* the current polygon header, from which the global parameter is built */
static struct polygon_header current_header;
/* current_header's type when the global parameter was last built from it */
static KMDWORD current_header_type;

/* f's bits as a KMDWORD. the tile accelerator takes a color channel as a
 * float */
#define FLOAT_WORD(f) (*(KMDWORD *)&(f))
/* f, a color channel from 0 to 1, as a byte: f times 255, truncated */
#define CHANNEL(f) ((KMDWORD)(KMINT32)((f) * 255.0F))

/* control's header type. its sprite, modifier list and volumes bits make the
 * index's high three bits. its color type and offset color bit make the low
 * three */
#define HEADER_TYPE(control)                                                   \
    header_types[((control) & PCW_SPRITE_BIT) >> 24 |                          \
                 ((control) & PCW_MODIFIER_LIST) >> 20 |                       \
                 ((control) & PCW_VOLUMES) >> 3 |                              \
                 ((control) & PCW_COLOR_HIGH) >> 3 |                           \
                 ((control) & PCW_COLOR_LOW) >> 3 |                            \
                 ((control) & PCW_OFFSET) >> 2]

/* write volume's face or offset color at out: alpha, red, green and blue, a
 * word each */
#define PUT_COLOR(out, volume, color)                                          \
    *(out)++ = FLOAT_WORD((volume).color##_alpha);                             \
    *(out)++ = FLOAT_WORD((volume).color##_red);                               \
    *(out)++ = FLOAT_WORD((volume).color##_green);                             \
    *(out)++ = FLOAT_WORD((volume).color##_blue)

/* volume's face or offset color in one word, a byte a channel, alpha
 * highest */
#define PACKED(volume, color)                                                  \
    (CHANNEL((volume).color##_alpha) << 24 |                                   \
     CHANNEL((volume).color##_red) << 16 |                                     \
     CHANNEL((volume).color##_green) << 8 | CHANNEL((volume).color##_blue))

/* the switch cases for the header types up to HEADER_SPRITE. each writes its
 * type's words after the first four. a case moves out past the words it leaves
 * unwritten, so every header takes 8 or 16 words */
#define HEADER_WORD_CASES(out)                                                 \
    case HEADER_PLAIN:                                                         \
        (out) += 4;                                                            \
        break;                                                                 \
    case HEADER_INTENSITY:                                                     \
        PUT_COLOR(out, current_header.volume[0], face);                        \
        break;                                                                 \
    case HEADER_INTENSITY_OFFSET:                                              \
        (out) += 4;                                                            \
        PUT_COLOR(out, current_header.volume[0], face);                        \
        PUT_COLOR(out, current_header.volume[0], offset);                      \
        break;                                                                 \
    case HEADER_TWO_VOLUMES:                                                   \
        *(out)++ = current_header.volume[1].tsp;                               \
        *(out)++ = current_header.volume[1].texture;                           \
        (out) += 2;                                                            \
        break;                                                                 \
    case HEADER_TWO_VOLUMES_INTENSITY:                                         \
        *(out)++ = current_header.volume[1].tsp;                               \
        *(out)++ = current_header.volume[1].texture;                           \
        (out) += 2;                                                            \
        PUT_COLOR(out, current_header.volume[0], face);                        \
        PUT_COLOR(out, current_header.volume[1], face);                        \
        break;                                                                 \
    case HEADER_SPRITE:                                                        \
        *(out)++ = PACKED(current_header.volume[0], face);                     \
        *(out)++ = PACKED(current_header.volume[0], offset);                   \
        (out) += 2;                                                            \
        break

/* build the global parameter in kmiGlobalWork from current_header.
 * kmiCurrentListType and kmiCurrentListState.ListType take the header's
 * ListType. kmiCurrentListState.GlobalParamSize takes the parameter's bytes, 32
 * or 64. a header in a modifier list takes 32 bytes. only its first two words
 * are written, the control word and volume[1].isp. the six words after
 * them keep what they held */
#define CREATE_GLOBAL_PARAMETER(out, start)                                    \
    (out) = (start) = &kmiGlobalWork->control;                                 \
    current_header_type = HEADER_TYPE(current_header.control);                 \
    *(out)++ = current_header.control;                                         \
    kmiCurrentListType =                                                       \
        (current_header.control & PCW_LIST) >> PCW_LIST_SHIFT;                 \
    if (!(kmiCurrentListType & LIST_MODIFIER)) {                               \
        *(out)++ = current_header.volume[0].isp;                               \
        *(out)++ = current_header.volume[0].tsp;                               \
        *(out)++ = current_header.volume[0].texture;                           \
        switch (current_header_type) {                                         \
            HEADER_WORD_CASES(out);                                            \
        }                                                                      \
    } else {                                                                   \
        *(out)++ = current_header.volume[1].isp;                               \
        (out) += 6;                                                            \
    }                                                                          \
    kmiCurrentListState.ListType = kmiCurrentListType;                         \
    kmiCurrentListState.GlobalParamSize = (char *)(out) - (char *)(start)

KMDWORD kmiConvertUVnum(KMDWORD size)
{
    if (size == KM_MAPSIZE_8) {
        size = 0;
    } else if (size == KM_MAPSIZE_16) {
        size = 1;
    } else if (size == KM_MAPSIZE_32) {
        size = 2;
    } else if (size == KM_MAPSIZE_64) {
        size = 3;
    } else if (size == KM_MAPSIZE_128) {
        size = 4;
    } else if (size == KM_MAPSIZE_256) {
        size = 5;
    } else if (size == KM_MAPSIZE_512) {
        size = 6;
    } else if (size == KM_MAPSIZE_1024) {
        size = 7;
    }
    return size;
}

void kmiCreateGlobalParameter(void)
{
    register KMDWORD *out;
    KMDWORD *start;

    CREATE_GLOBAL_PARAMETER(out, start);
}

KMSTATUS kmProcessVertexRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    KMDWORD value;
    KMDWORD changes;
    KMDWORD isp = pVertexContext->ISPPARAMBUFFER;
    KMDWORD tsp = pVertexContext->TSPPARAMBUFFER;
    KMDWORD texture = pVertexContext->TexturePARAMBUFFER;
    KMDWORD control = pVertexContext->GLOBALPARAMBUFFER;
    /* the TSP word's filter code for each FilterMode */
    KMDWORD filter_codes[4] = {0, 2, 1, 3};

    changes = pVertexContext->RenderState;

    if (changes & KM_DEPTHMODE) {
        isp = (isp & ~ISP_DEPTH) |
              ((KMDWORD)pVertexContext->DepthMode << ISP_DEPTH_SHIFT);
    }
    if (changes & KM_CULLINGMODE) {
        isp = (isp & ~ISP_CULL) |
              ((KMDWORD)pVertexContext->CullingMode << ISP_CULL_SHIFT);
    }
    if (changes & KM_ZWRITEDISABLE) {
        if (pVertexContext->bZWriteDisable) {
            isp = isp | ISP_Z_WRITE_DISABLE;
        } else {
            isp = isp & ~ISP_Z_WRITE_DISABLE;
        }
    }
    if (changes & KM_SHADINGMODE) {
        isp =
            (isp & ~ISP_TEXTURE) |
            (((KMDWORD)pVertexContext->ShadingMode >> 1) << ISP_TEXTURE_SHIFT);
    }
    if (changes & KM_USESPECULAR) {
        isp = (isp & ~ISP_OFFSET) |
              (pVertexContext->bUseSpecular << ISP_OFFSET_SHIFT);
    }
    if (changes & KM_SHADINGMODE) {
        isp = (isp & ~ISP_GOURAUD) |
              (((KMDWORD)pVertexContext->ShadingMode & 1) << ISP_GOURAUD_SHIFT);
    }
    if (changes & KM_UVFORMAT) {
        isp = (isp & ~ISP_UV16) |
              ((KMDWORD)pVertexContext->UVFormat << ISP_UV16_SHIFT);
    }
    if (changes & KM_DCALCEXACT) {
        if (pVertexContext->bDCalcExact) {
            isp = isp | ISP_EXACT_D;
        } else {
            isp = isp & ~ISP_EXACT_D;
        }
    }

    if (changes & KM_SRCBLENDINGMODE) {
        switch (pVertexContext->SRCBlendingMode) {
        case KM_BOTHINVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_BOTHSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_DESTALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_DST_ALPHA);
            break;
        case KM_DESTCOLOR:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_OTHER_COLOR);
            break;
        case KM_INVDESTALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_DST_ALPHA);
            break;
        case KM_INVDESTCOLOR:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_OTHER_COLOR);
            break;
        case KM_INVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            break;
        case KM_SRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            break;
        case KM_ONE:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_ONE);
            break;
        case KM_ZERO:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_ZERO);
            break;
        }
    }
    if (changes & KM_DSTBLENDINGMODE) {
        switch (pVertexContext->DSTBlendingMode) {
        case KM_BOTHINVSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_INV_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_BOTHSRCALPHA:
            tsp = (tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_DESTALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_DST_ALPHA);
            break;
        case KM_INVDESTALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_DST_ALPHA);
            break;
        case KM_INVSRCALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_SRC_ALPHA);
            break;
        case KM_INVSRCCOLOR:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_INV_OTHER_COLOR);
            break;
        case KM_SRCALPHA:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
            break;
        case KM_SRCCOLOR:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_OTHER_COLOR);
            break;
        case KM_ONE:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_ONE);
            break;
        case KM_ZERO:
            tsp = (tsp & ~TSP_DST) | DST(BLEND_ZERO);
            break;
        }
    }
    if (changes & KM_SRCSELECT) {
        if (pVertexContext->bSRCSel) {
            tsp = tsp | TSP_SRC_SELECT;
        } else {
            tsp = tsp & ~TSP_SRC_SELECT;
        }
    }
    if (changes & KM_DSTSELECT) {
        if (pVertexContext->bDSTSel) {
            tsp = tsp | TSP_DST_SELECT;
        } else {
            tsp = tsp & ~TSP_DST_SELECT;
        }
    }
    if (changes & KM_FOGMODE) {
        value = pVertexContext->FogMode;
        value &= 3;
        tsp = (tsp & ~TSP_FOG) | (value << TSP_FOG_SHIFT);
    }
    if (changes & KM_COLORCLAMP) {
        if (pVertexContext->bColorClamp) {
            tsp = tsp | TSP_COLOR_CLAMP;
        } else {
            tsp = tsp & ~TSP_COLOR_CLAMP;
        }
    }
    if (changes & KM_USEALPHA) {
        if (pVertexContext->bUseAlpha) {
            tsp = tsp | TSP_ALPHA;
        } else {
            tsp = tsp & ~TSP_ALPHA;
        }
    }
    if (changes & KM_IGNORETEXTUREALPHA) {
        if (pVertexContext->bIgnoreTextureAlpha) {
            tsp = tsp | TSP_IGNORE_ALPHA;
        } else {
            tsp = tsp & ~TSP_IGNORE_ALPHA;
        }
    }
    if (changes & KM_CLAMPUV) {
        tsp = (tsp & ~TSP_CLAMP) |
              ((KMDWORD)pVertexContext->ClampUV << TSP_CLAMP_SHIFT);
    }
    if (changes & KM_FLIPUV) {
        tsp = (tsp & ~TSP_FLIP) | (pVertexContext->FlipUV << TSP_FLIP_SHIFT);
    }
    if (changes & KM_FILTERMODE) {
        value = pVertexContext->FilterMode;
        value = filter_codes[value];
        tsp = (tsp & ~TSP_FILTER) | (value << TSP_FILTER_SHIFT);
    }
    if (changes & KM_SUPERSAMPLE) {
        if (pVertexContext->bSuperSample) {
            tsp = tsp | TSP_SUPERSAMPLE;
        } else {
            tsp = tsp & ~TSP_SUPERSAMPLE;
        }
    }
    if (changes & KM_MIPMAPDADJUST) {
        value = pVertexContext->MipMapAdjust & 15;
        if (value == 0) {
            value = KM_MIPMAP_D_ADJUST_1_00;
        }
        tsp = (tsp & ~TSP_MIPMAP_D) | (value << TSP_MIPMAP_D_SHIFT);
    }
    if (changes & KM_TEXTURESHADINGMODE) {
        value = (pVertexContext->TextureShadingMode & 3) << TSP_SHADING_SHIFT;
        tsp = (tsp & ~TSP_SHADING) | value;
    }
    if ((pVertexContext->ShadingMode >> 1) == 1 &&
        pVertexContext->pTextureSurfaceDesc != NULL) {
        value = (tsp & ~TSP_U_SIZE) |
                (kmiConvertUVnum(pVertexContext->pTextureSurfaceDesc->u0.Width)
                 << TSP_U_SIZE_SHIFT);
        tsp = (value & ~TSP_V_SIZE) |
              kmiConvertUVnum(pVertexContext->pTextureSurfaceDesc->u1.Height);
    }

    if ((pVertexContext->ShadingMode >> 1) == 1 &&
        pVertexContext->pTextureSurfaceDesc != NULL) {
        texture = (texture & ~TEX_MIPMAP) |
                  ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                    KM_SURFACEFLAGS_MIPMAPED)
                   << 31);
        texture = (texture & ~TEX_VQ) |
                  ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                    KM_SURFACEFLAGS_VQ)
                   << 27);
        texture =
            (texture & ~TEX_FORMAT) |
            (pVertexContext->pTextureSurfaceDesc->PixelFormat & TEX_FORMAT);
        if ((texture & TEX_FORMAT) == KM_PIXELFORMAT_PALETTIZED_4BPP ||
            (texture & TEX_FORMAT) == KM_PIXELFORMAT_PALETTIZED_8BPP) {
            texture = (texture & ~TEX_PALETTE) |
                      ((pVertexContext->PaletteBank & 63) << TEX_PALETTE_SHIFT);
        } else {
            texture = (texture & ~TEX_NOT_TWIDDLED) |
                      ((~(pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                          KM_SURFACEFLAGS_TWIDDLED) &
                        KM_SURFACEFLAGS_TWIDDLED)
                       << 24);
            texture = (texture & ~TEX_STRIDE) |
                      ((pVertexContext->pTextureSurfaceDesc->fSurfaceFlags &
                        KM_SURFACEFLAGS_STRIDE)
                       << 21);
        }
        texture = (texture & ~TEX_ADDRESS) |
                  ((KMDWORD)pVertexContext->pTextureSurfaceDesc->pSurface >>
                   TEX_ADDRESS_SHIFT);
    }

    if (changes & KM_PARAMTYPE) {
        value = pVertexContext->ParamType;
        if (value == KM_POLYGON) {
            control = (control & ~PCW_TYPE) | PCW_POLYGON;
        }
        if (value == KM_MODIFIERVOLUME) {
            control = (control & ~PCW_TYPE) | PCW_POLYGON;
        }
        if (value == KM_SPRITE) {
            control = (control & ~PCW_TYPE) | PCW_SPRITE;
        }
    }
    if (changes & KM_LISTTYPE) {
        control = (control & ~PCW_LIST) |
                  (pVertexContext->ListType << PCW_LIST_SHIFT);
    }
    control = control | PCW_GROUP;
    if (changes & KM_STRIPLENGTH) {
        control = (control & ~PCW_STRIP) |
                  (pVertexContext->StripLength << PCW_STRIP_SHIFT);
    } else {
        control = (control & ~PCW_STRIP) |
                  (kmiDeviceExtension.strip_length << PCW_STRIP_SHIFT);
    }
    if (changes & KM_USERCLIPMODE) {
        control = (control & ~PCW_CLIP) |
                  (pVertexContext->UserClipMode << PCW_CLIP_SHIFT);
    }
    /* PCW_SHADOW and PCW_VOLUMES start clear. a modifier volume's last polygon
     * in a modifier list then takes PCW_VOLUMES. with KM_MODIFIER among the
     * changes, an odd SelectModifier marks a polygon that a modifier volume
     * touches. such a polygon takes PCW_SHADOW, and two_volumes as its
     * PCW_VOLUMES */
    if ((pVertexContext->ModifierInstruction & MODIFIER_LAST) &&
        (pVertexContext->ListType & LIST_MODIFIER)) {
        control = (control & ~(PCW_SHADOW | PCW_VOLUMES)) | PCW_VOLUMES;
    } else {
        control = control & ~(PCW_SHADOW | PCW_VOLUMES);
    }
    if (changes & KM_MODIFIER) {
        if (pVertexContext->SelectModifier & 1) {
            control =
                (control & ~PCW_SHADOW) |
                ((KMDWORD)pVertexContext->SelectModifier << PCW_SHADOW_SHIFT);
            control =
                (control & ~PCW_VOLUMES) | (two_volumes << PCW_VOLUMES_SHIFT);
        }
    }
    if (changes & KM_COLORTYPE) {
        control = (control & ~PCW_COLOR) |
                  (pVertexContext->ColorType << PCW_COLOR_SHIFT);
    }
    if (changes & KM_SHADINGMODE) {
        control =
            (control & ~PCW_TEXTURE) |
            (((KMDWORD)pVertexContext->ShadingMode >> 1) << PCW_TEXTURE_SHIFT);
    }
    if (changes & KM_SHADINGMODE) {
        control =
            (control & ~PCW_GOURAUD) |
            (((KMDWORD)pVertexContext->ShadingMode & 1) << PCW_GOURAUD_SHIFT);
    }
    if (changes & KM_USESPECULAR) {
        if (pVertexContext->bUseSpecular) {
            control |= PCW_OFFSET;
        } else {
            control &= ~PCW_OFFSET;
        }
    }
    if (changes & KM_UVFORMAT) {
        control = (control & ~PCW_UV16) | pVertexContext->UVFormat;
    }

    value = control & PCW_KEPT;
    pVertexContext->ISPPARAMBUFFER = isp & ISP_KEPT;
    pVertexContext->TSPPARAMBUFFER = tsp;
    pVertexContext->TexturePARAMBUFFER = texture;
    pVertexContext->GLOBALPARAMBUFFER = value;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetVertexRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    register KMDWORD *out;
    KMDWORD *start;

    current_header.control = pVertexContext->GLOBALPARAMBUFFER;
    current_header.volume[0].isp = pVertexContext->ISPPARAMBUFFER;
    current_header.volume[0].tsp = pVertexContext->TSPPARAMBUFFER;
    if (((current_header.control >> PCW_LIST_SHIFT) &
         (PCW_LIST >> PCW_LIST_SHIFT)) == KM_OPAQUE_POLYGON) {
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~(TSP_SRC | TSP_DST)) |
            (SRC(BLEND_ONE) | DST(BLEND_ZERO));
    }
    current_header.volume[0].texture = pVertexContext->TexturePARAMBUFFER;
    current_header.volume[0].face_alpha = pVertexContext->fFaceColorAlpha;
    current_header.volume[0].face_red = pVertexContext->fFaceColorRed;
    current_header.volume[0].face_green = pVertexContext->fFaceColorGreen;
    current_header.volume[0].face_blue = pVertexContext->fFaceColorBlue;
    current_header.volume[0].offset_alpha = pVertexContext->fOffsetColorAlpha;
    current_header.volume[0].offset_red = pVertexContext->fOffsetColorRed;
    current_header.volume[0].offset_green = pVertexContext->fOffsetColorGreen;
    current_header.volume[0].offset_blue = pVertexContext->fOffsetColorBlue;
    current_header.volume[1].isp = pVertexContext->ModifierInstruction;

    CREATE_GLOBAL_PARAMETER(out, start);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetModifierRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    KMDWORD *out;
    KMDWORD *start;

    current_header.volume[1].tsp = pVertexContext->TSPPARAMBUFFER;
    current_header.volume[1].texture = pVertexContext->TexturePARAMBUFFER;
    current_header.volume[1].face_alpha = pVertexContext->fFaceColorAlpha;
    current_header.volume[1].face_red = pVertexContext->fFaceColorRed;
    current_header.volume[1].face_green = pVertexContext->fFaceColorGreen;
    current_header.volume[1].face_blue = pVertexContext->fFaceColorBlue;
    start = &kmiGlobalWork->control;
    out = start;
    current_header_type = HEADER_TYPE(current_header.control);
    *out++ = current_header.control;
    kmiCurrentListType = (current_header.control & PCW_LIST) >> PCW_LIST_SHIFT;
    if (!(kmiCurrentListType & LIST_MODIFIER)) {
        *out++ = current_header.volume[0].isp;
        *out++ = current_header.volume[0].tsp;
        *out++ = current_header.volume[0].texture;
        switch (current_header_type) {
            HEADER_WORD_CASES(out);
        default:
            break;
        }
    } else {
        *out++ = current_header.volume[1].isp;
        out += 6;
    }
    kmiCurrentListState.ListType = kmiCurrentListType;
    kmiCurrentListState.GlobalParamSize = (char *)out - (char *)start;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetStripLength(KMINT32 StripLength)
{
    kmiDeviceExtension.strip_length = StripLength;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetCheapShadowMode(KMINT32 nIntensity)
{
    KMDWORD value;

    if (nIntensity < 0) {
        two_volumes = 1;
    } else {
        two_volumes = 0;
    }
    value = ((1 - two_volumes) * SHADOW_ON) | (KMBYTE)nIntensity;
    kmiWriteRegister(SHADOW_SCALE, value);
    return KMSTATUS_SUCCESS;
}

PKMDWORD *kmiPutGlobalParam(void)
{
    kmiDstVertexBuffer = kmiCurrentVertexBuff + kmiCurrentListType;
    kmiMemCopy8(*kmiDstVertexBuffer, (PKMDWORD)kmiGlobalWork, kmiGlobalNum * 4);
    *kmiDstVertexBuffer += kmiGlobalNum;
    return kmiDstVertexBuffer;
}

KMSTATUS kmChangeContextColorType(KMINT32 Color)
{
    current_header.control =
        (current_header.control & ~PCW_COLOR) | (Color << PCW_COLOR_SHIFT);
    kmiGlobalWork->control = current_header.control;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextDepthMode(KMINT32 DepthMode)
{
    current_header.volume[0].isp = (current_header.volume[0].isp & ~ISP_DEPTH) |
                                   (DepthMode << ISP_DEPTH_SHIFT);
    kmiGlobalWork->isp = current_header.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextCullingMode(KMINT32 CullingMode)
{
    current_header.volume[0].isp = (current_header.volume[0].isp & ~ISP_CULL) |
                                   (CullingMode << ISP_CULL_SHIFT);
    kmiGlobalWork->isp = current_header.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextZWriteDisable(KMBOOLEAN fZWriteDisable)
{
    if (fZWriteDisable) {
        current_header.volume[0].isp =
            current_header.volume[0].isp | ISP_Z_WRITE_DISABLE;
    } else {
        current_header.volume[0].isp =
            current_header.volume[0].isp & ~ISP_Z_WRITE_DISABLE;
    }
    kmiGlobalWork->isp = current_header.volume[0].isp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextSRCBlendMode(KMINT32 SRCBlend)
{
    switch (SRCBlend) {
    case KM_BOTHINVSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_BOTHSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_DESTALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_DST_ALPHA);
        break;
    case KM_DESTCOLOR:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_OTHER_COLOR);
        break;
    case KM_INVDESTALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_DST_ALPHA);
        break;
    case KM_INVDESTCOLOR:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_OTHER_COLOR);
        break;
    case KM_INVSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        break;
    case KM_SRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        break;
    case KM_ONE:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_ONE);
        break;
    case KM_ZERO:
        current_header.volume[0].tsp = current_header.volume[0].tsp & ~TSP_SRC;
        break;
    default:
        break;
    }
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextDSTBlendMode(KMINT32 DSTBlend)
{
    switch (DSTBlend) {
    case KM_BOTHINVSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) |
            SRC(BLEND_INV_SRC_ALPHA);
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_BOTHSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_SRC) | SRC(BLEND_SRC_ALPHA);
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_DESTALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_DST_ALPHA);
        break;
    case KM_INVDESTALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_DST_ALPHA);
        break;
    case KM_INVSRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_SRC_ALPHA);
        break;
    case KM_INVSRCCOLOR:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) |
            DST(BLEND_INV_OTHER_COLOR);
        break;
    case KM_SRCALPHA:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_SRC_ALPHA);
        break;
    case KM_SRCCOLOR:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_OTHER_COLOR);
        break;
    case KM_ONE:
        current_header.volume[0].tsp =
            (current_header.volume[0].tsp & ~TSP_DST) | DST(BLEND_ONE);
        break;
    case KM_ZERO:
        current_header.volume[0].tsp = current_header.volume[0].tsp & ~TSP_DST;
        break;
    default:
        break;
    }
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextFogMode(KMINT32 FogMode)
{
    current_header.volume[0].tsp = (current_header.volume[0].tsp & ~TSP_FOG) |
                                   ((KMDWORD)FogMode << TSP_FOG_SHIFT);
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextFlipUV(KMINT32 FlipMode)
{
    current_header.volume[0].tsp = (current_header.volume[0].tsp & ~TSP_FLIP) |
                                   (FlipMode << TSP_FLIP_SHIFT);
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextClampUV(KMINT32 ClampMode)
{
    current_header.volume[0].tsp = (current_header.volume[0].tsp & ~TSP_CLAMP) |
                                   (ClampMode << TSP_CLAMP_SHIFT);
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextFilterMode(KMINT32 FilterMode)
{
    /* the TSP word's filter code for each FilterMode */
    KMDWORD filter_codes[4] = {0, 2, 1, 3};

    FilterMode = filter_codes[FilterMode];
    current_header.volume[0].tsp =
        (current_header.volume[0].tsp & ~TSP_FILTER) |
        ((KMDWORD)FilterMode << TSP_FILTER_SHIFT);
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextSuperSample(KMBOOLEAN fEnable)
{
    if (fEnable) {
        current_header.volume[0].tsp =
            current_header.volume[0].tsp | TSP_SUPERSAMPLE;
    } else {
        current_header.volume[0].tsp =
            current_header.volume[0].tsp & ~TSP_SUPERSAMPLE;
    }
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextTextureShadingMode(KMINT32 TexShadingmode)
{
    current_header.volume[0].tsp =
        (current_header.volume[0].tsp & ~TSP_SHADING) |
        (TexShadingmode << TSP_SHADING_SHIFT);
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextColorClamp(KMBOOLEAN fColorClamp)
{
    if (fColorClamp) {
        current_header.volume[0].tsp =
            current_header.volume[0].tsp | TSP_COLOR_CLAMP;
    } else {
        current_header.volume[0].tsp =
            current_header.volume[0].tsp & ~TSP_COLOR_CLAMP;
    }
    kmiGlobalWork->tsp = current_header.volume[0].tsp;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextPaletteBank(KMDWORD Bank)
{
    if ((current_header.volume[0].texture & TEX_FORMAT) ==
            KM_PIXELFORMAT_PALETTIZED_4BPP ||
        (current_header.volume[0].texture & TEX_FORMAT) ==
            KM_PIXELFORMAT_PALETTIZED_8BPP) {
        current_header.volume[0].texture =
            (current_header.volume[0].texture & ~TEX_PALETTE) |
            ((Bank & 63) << TEX_PALETTE_SHIFT);
        kmiGlobalWork->texture = current_header.volume[0].texture;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextStripLength(KMINT32 StripLength)
{
    current_header.control = (current_header.control & ~PCW_STRIP) |
                             (StripLength << PCW_STRIP_SHIFT) | PCW_GROUP;
    kmiGlobalWork->control = current_header.control;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeContextUserClipMode(KMINT32 UserClipMode)
{
    current_header.control = (current_header.control & ~PCW_CLIP) |
                             (UserClipMode << PCW_CLIP_SHIFT) | PCW_GROUP;
    kmiGlobalWork->control = current_header.control;
    return KMSTATUS_SUCCESS;
}
