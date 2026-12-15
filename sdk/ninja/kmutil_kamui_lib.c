/* Kamui's utilities: texture twiddling, dithering and mipmapping, frame
 * buffer to BMP conversion, and pass tables */
#include <kamui.h>
#include <sg_xpt.h>

/* a texel of a KM_TEXTURE_BMP texture, which as a little-endian word is
 * 0xRRGGBBAA */
struct texel {
    KMBYTE alpha;
    KMBYTE blue;
    KMBYTE green;
    KMBYTE red;
};

/* one column of filter_row's four rows, summed by channel with the rows
 * weighted 1, 2, 2 and 1 */
struct column_sum {
    int red;
    int green;
    int blue;
    int alpha;
};

/* the channels, in the order dither_texels keeps their errors */
enum { RED, GREEN, BLUE, ALPHA, CHANNELS };

/* the chip the pass tables are for, a KMU_TARGET_ value. a CLX chip is the
 * CLX1 or the CLX2 */
static KMDWORD pass_target = KMU_TARGET_CLX2;

#ifdef KAMUI_111
/* under KAMUI_111 the file holds a build string, which kmuiBtBuild points
 * to. the image has the string after mip_offset, so here it is only declared,
 * for kmuiBtBuild's initializer */
static const char build_string[48];
const char *const kmuiBtBuild = build_string;
#endif

/* the bytes a pixel takes in the BMP rows kmuConvertFBtoBMP writes */
#define BMP_PIXEL_BYTES 3

/* where each level starts in a twiddled texture with mipmaps, in bytes. the 1
 * by 1 level starts 2 bytes in. each larger level follows the one before it,
 * at 2 bytes a texel */
static const int mip_offset[MIPMAP_LEVELS] = {
    2, 4, 12, 44, 172, 684, 2732, 10924, 43692, 174764, 699052,
};

#ifdef KAMUI_111
static const char build_string[] =
    "\nKMUTIL Ver 1.0.0.0 Build:Jul 26 1999 19:23:26\n";
#endif

/* each check_ function tests table[pass] against one rule. a rule that names a
 * chip holds only while pass_target is that chip. each returns KMU_PASS_OK or
 * the rule's KMU_PASS_ERROR_ value. an error sets *pPass to the number of the
 * pass at fault, counted from 1 */
static KMUPASSSTATUS check_param_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                      PKMUINT32 pPass);
static KMUPASSSTATUS check_list_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass);
static KMUPASSSTATUS check_mipmap(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass);
static KMUPASSSTATUS check_fog(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                               PKMUINT32 pPass);
static KMUPASSSTATUS check_filter(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass);
static KMUPASSSTATUS check_texture_shading(PPKMVERTEXCONTEXT table,
                                           KMUINT32 pass, PKMUINT32 pPass);
static KMUPASSSTATUS check_color_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                      PKMUINT32 pPass);
static KMUPASSSTATUS check_shading(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                   PKMUINT32 pPass);
static KMUPASSSTATUS check_user_clip(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass);
static KMUPASSSTATUS check_trilinear(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass);
static KMUPASSSTATUS check_sprite(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass);
static KMUPASSSTATUS check_blending(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                    PKMUINT32 pPass);
static KMUPASSSTATUS check_modifier(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                    PKMUINT32 pPass);
static KMUINT32 trilinear_passes(PKMVERTEXCONTEXT context);
static void trilinear_fill(PPKMVERTEXCONTEXT table);
static int mip_level(int width, int height);
static void make_mipmaps(PKMDWORD output, PKMDWORD input, KMBOOLEAN dither,
                         int size, KMDWORD format);
static int nearest_3_bits(int value);
static int error_6(int value);
static int error_5(int value);
static int error_4(int value);
static void dither_texels(struct texel *texels, int width, int height,
                          KMDWORD format);
static void twiddle(KMWORD *output, struct texel *input, int size,
                    KMDWORD format);
static void filter_row(struct texel *row0, struct texel *row1,
                       struct texel *row2, struct texel *row3,
                       struct texel *output, int width);
static void halve(struct texel *texels, int width, int height);

KMSTATUS kmuCreateTwiddledTexture(PKMDWORD pOutputTexture,
                                  PKMDWORD pInputTexture, KMBOOLEAN bAutoMipMap,
                                  KMBOOLEAN bDither, KMINT32 USize,
                                  KMTEXTURETYPE nTextureType)
{
    KMDWORD format;
    PKMDWORD output = pOutputTexture;
    PKMDWORD input = pInputTexture;

    /* this tests the range alone. a USize within it that is no power of two
     * passes */
    if (USize < KM_MAPSIZE_8 || USize > KM_MAPSIZE_1024) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    nTextureType = (KMBYTE)nTextureType;
    switch (nTextureType) {
    case KM_TEXTURE_ARGB1555:
        format = KM_PIXELFORMAT_ARGB1555;
        break;
    case KM_TEXTURE_RGB565:
        format = KM_PIXELFORMAT_RGB565;
        break;
    case KM_TEXTURE_ARGB4444:
        format = KM_PIXELFORMAT_ARGB4444;
        break;
    default:
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if (bAutoMipMap == TRUE) {
        make_mipmaps(output, input, bDither, USize, format);
    } else {
        if (bDither == TRUE) {
            dither_texels((struct texel *)input, USize, USize, format);
        }
        twiddle((KMWORD *)output, (struct texel *)input, USize, format);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmuConvertFBtoBMP(PKMDWORD pOutputData, PKMDWORD pInputData,
                           KMINT32 nWidth, KMINT32 nHeight, KMBPPMODE nBpp)
{
    KMBYTE *out = (KMBYTE *)pOutputData;
    KMWORD *in;
    int x;
    int y;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    KMBYTE a;
    KMBYTE r;
    KMBYTE g;
    KMBYTE b;

    for (y = nHeight - 1; y >= 0; --y) {
        in = (KMWORD *)pInputData + (y * nWidth);
        for (x = 0; x < nWidth; ++x, ++in) {
            /* NOLINTNEXTLINE(clang-diagnostic-switch) */
            switch (nBpp) {
            case KM_DSPBPP_RGB565:
                a = 0xff;
                r = (*in & 0xf800) >> 8;
                g = (*in & 0x07e0) >> 3;
                b = (*in & 0x001f) << 3;
                break;
            case KM_DSPBPP_RGB555:
                a = 0xff;
                r = (*in & 0x7c00) >> 7;
                g = (*in & 0x03e0) >> 2;
                b = (*in & 0x001f) << 3;
                break;
            case KM_DSPBPP_ARGB1555:
                a = (*in & 0x8000) >> 8;
                r = (*in & 0x7c00) >> 7;
                g = (*in & 0x03e0) >> 2;
                b = (*in & 0x001f) << 3;
                break;
#ifdef NONMATCHING
            /* the port refuses an nBpp the switch doesn't name. the @bug below
             * says what the original does with one */
            default:
                return KMSTATUS_INVALID_DISPLAY_MODE;
#endif
            }
            /* @bug the switch has no case for an nBpp of KM_DSPBPP_RGB888 or
             * KM_DSPBPP_ARGB8888. r, g and b are then written unset */
            out[0] = b;
            out[1] = g;
            out[2] = r;
            out += BMP_PIXEL_BYTES;
        }
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmuSetTarget(KMDWORD dwTarget)
{
    pass_target = dwTarget;
    return KMSTATUS_SUCCESS;
}

KMUPASSSTATUS kmuGeneratePassTable(PKMVERTEXCONTEXT pVertexContext,
                                   KMUINT32 nNumContext,
                                   PPKMVERTEXCONTEXT ppVertexContextTable,
                                   PKMUINT32 pPass)
{
    KMUINT32 i;

    if (pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) {
        if (pVertexContext == NULL) {
            return KMU_PASS_ERROR_VERTEXCONTEXT;
        }
        *pPass = trilinear_passes(pVertexContext);
        if (!ppVertexContextTable) {
            return KMU_PASS_OK;
        }
        if (nNumContext < *pPass) {
            return KMU_PASS_ERROR_VERTEXCONTEXT_PASS;
        }
        for (i = 0; i < *pPass; ++i) {
            *ppVertexContextTable[i] = *pVertexContext;
        }
        trilinear_fill(ppVertexContextTable);
    }
    if (pass_target == KMU_TARGET_ARC1) {
        return KMU_PASS_ERROR_NOT_IMPLEMENTED;
    }
    return KMU_PASS_OK;
}

KMUPASSSTATUS kmuCheckPassTable(PPKMVERTEXCONTEXT ppVertexContextTable,
                                KMUINT32 nNumContext, PKMUINT32 pPass)
{
    KMUINT32 i;
    KMUPASSSTATUS status;

    if (nNumContext < 1) {
        *pPass = 0;
        return KMU_PASS_ERROR_VERTEXCONTEXT_PASS;
    }
    for (i = 0; i < nNumContext; ++i) {
        if (ppVertexContextTable[i]) {
            status = check_param_type(ppVertexContextTable, i, pPass);
            if (status) {
                goto done;
            }
            status = check_list_type(ppVertexContextTable, i, pPass);
            if (status) {
                goto done;
            }
            status = check_mipmap(ppVertexContextTable, i, pPass);
            if (status) {
                goto done;
            }
            if (pass_target == KMU_TARGET_ARC1) {
                status = check_fog(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_filter(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_texture_shading(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_color_type(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_shading(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
            }
            if (pass_target == KMU_TARGET_CLX1 ||
                pass_target == KMU_TARGET_CLX2) {
                status = check_user_clip(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_trilinear(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
                status = check_sprite(ppVertexContextTable, i, pPass);
                if (status) {
                    goto done;
                }
            }
            status = check_blending(ppVertexContextTable, i, pPass);
            if (status) {
                goto done;
            }
            status = check_modifier(ppVertexContextTable, i, pPass);
            if (status == KMU_PASS_OK) {
            } else {
                goto done;
            }
        } else {
            /* @bug *pPass is the null entry's index, counted from 0. every
             * other failure counts from 1, check_trilinear's null entries
             * among them */
            *pPass = i;
            return KMU_PASS_ERROR_VERTEXCONTEXT;
        }
    }
done:
    return status;
}

/* ParamType must be KM_POLYGON or KM_MODIFIERVOLUME, or on a CLX chip
 * KM_SPRITE */
static KMUPASSSTATUS check_param_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                      PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) {
        if (context->ParamType != KM_POLYGON &&
            context->ParamType != KM_MODIFIERVOLUME &&
            context->ParamType != KM_SPRITE) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_PARAMTYPE;
        }
    }
    if (pass_target == KMU_TARGET_ARC1) {
        if (context->ParamType != KM_POLYGON &&
            context->ParamType != KM_MODIFIERVOLUME) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_PARAMTYPE;
        }
    }
    return KMU_PASS_OK;
}

/* a polygon or a sprite goes in the opaque or the translucent list. the CLX2
 * has the punch-through list for them too. a modifier volume goes in the
 * opaque or the translucent modifier list */
static KMUPASSSTATUS check_list_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) {
        if (context->ParamType == KM_POLYGON ||
            context->ParamType == KM_SPRITE) {
            if (pass_target == KMU_TARGET_CLX2) {
                if (context->ListType != KM_OPAQUE_POLYGON &&
                    context->ListType != KM_TRANS_POLYGON &&
                    context->ListType != KM_PUNCHTHROUGH_POLYGON) {
                    *pPass = pass + 1;
                    return KMU_PASS_ERROR_LISTTYPE;
                }
            }
            if (pass_target == KMU_TARGET_CLX1) {
                if (context->ListType != KM_OPAQUE_POLYGON &&
                    context->ListType != KM_TRANS_POLYGON) {
                    *pPass = pass + 1;
                    return KMU_PASS_ERROR_LISTTYPE;
                }
            }
        }
    }
    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON) {
        if (context->ListType != KM_OPAQUE_POLYGON &&
            context->ListType != KM_TRANS_POLYGON) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_LISTTYPE;
        }
    }
    if (context->ParamType == KM_MODIFIERVOLUME) {
        if (context->ListType != KM_OPAQUE_MODIFIER &&
            context->ListType != KM_TRANS_MODIFIER) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_LISTTYPE;
        }
    }
    return KMU_PASS_OK;
}

/* a textured polygon or sprite needs a MipMapAdjust other than 0 */
static KMUPASSSTATUS check_mipmap(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) {
        if (context->ParamType == KM_POLYGON ||
            context->ParamType == KM_SPRITE) {
            if ((context->ShadingMode == KM_TEXTUREFLAT ||
                 context->ShadingMode == KM_TEXTUREGOURAUD) &&
                !context->MipMapAdjust) {
                *pPass = pass + 1;
                return KMU_PASS_ERROR_MIPMAP_D_ADJUST;
            }
        }
    }
    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON) {
        if ((context->ShadingMode == KM_TEXTUREFLAT ||
             context->ShadingMode == KM_TEXTUREGOURAUD) &&
            !context->MipMapAdjust) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_MIPMAP_D_ADJUST;
        }
    }
    return KMU_PASS_OK;
}

/* an ARC1 polygon can't have the FogMode KM_FOGTABLE_2 */
static KMUPASSSTATUS check_fog(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                               PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON &&
        context->FogMode == KM_FOGTABLE_2) {
        *pPass = pass + 1;
        return KMU_PASS_ERROR_FOGMODE;
    }
    return KMU_PASS_OK;
}

/* an ARC1 polygon with a texture can't have a trilinear FilterMode */
static KMUPASSSTATUS check_filter(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON) {
        KMINT32 value = context->ShadingMode;

        if (value == KM_TEXTUREFLAT || value == KM_TEXTUREGOURAUD) {
            if ((value = context->FilterMode) == KM_TRILINEAR_A ||
                value == KM_TRILINEAR_B) {
                *pPass = pass + 1;
                return KMU_PASS_ERROR_FILTERMODE;
            }
        }
    }
    return KMU_PASS_OK;
}

/* an ARC1 polygon with a texture can't have the TextureShadingMode
 * KM_DECAL */
static KMUPASSSTATUS check_texture_shading(PPKMVERTEXCONTEXT table,
                                           KMUINT32 pass, PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON) {
        KMINT32 shading = context->ShadingMode;

        if (shading == KM_TEXTUREFLAT || shading == KM_TEXTUREGOURAUD) {
            if (context->TextureShadingMode == KM_DECAL) {
                *pPass = pass + 1;
                return KMU_PASS_ERROR_TEXTURESHADINGMODE;
            }
        }
    }
    return KMU_PASS_OK;
}

/* an ARC1 polygon can't have the ColorType KM_INTENSITY_PREV_FACE_COL */
static KMUPASSSTATUS check_color_type(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                      PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON &&
        context->ColorType == KM_INTENSITY_PREV_FACE_COL) {
        *pPass = pass + 1;
        return KMU_PASS_ERROR_COLORTYPE;
    }
    return KMU_PASS_OK;
}

/* an ARC1 polygon can't have the ShadingMode KM_NOTEXTUREFLAT */
static KMUPASSSTATUS check_shading(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                   PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (pass_target == KMU_TARGET_ARC1 && context->ParamType == KM_POLYGON &&
        context->ShadingMode == KM_NOTEXTUREFLAT) {
        *pPass = pass + 1;
        return KMU_PASS_ERROR_SHADINGMODE;
    }
    return KMU_PASS_OK;
}

/* a pass on a CLX chip can't have the UserClipMode KM_USERCLIP_RESERVE */
static KMUPASSSTATUS check_user_clip(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if ((pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) &&
        context->UserClipMode == KM_USERCLIP_RESERVE) {
        *pPass = pass + 1;
        return KMU_PASS_ERROR_USERCLIPMODE;
    }
    return KMU_PASS_OK;
}

/* a trilinear filter's first pass must be followed by the passes
 * trilinear_fill makes for it. an opaque first pass has one, and a translucent
 * one two. a missing pass fails as KMU_PASS_ERROR_VERTEXCONTEXT. a pass with
 * other settings fails as KMU_PASS_ERROR_TRILINEAR_SETTING. *pPass is that
 * pass's number either way. the third pass's blending modes are not checked */
static KMUPASSSTATUS check_trilinear(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                     PKMUINT32 pPass)
{
    PPKMVERTEXCONTEXT passes = table + pass;
    PKMVERTEXCONTEXT first = passes[0];
    PKMVERTEXCONTEXT second = passes[1];
    PKMVERTEXCONTEXT third = passes[2];

    if (pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) {
        if (first->ListType == KM_OPAQUE_POLYGON &&
            (first->ShadingMode == KM_TEXTUREFLAT ||
             first->ShadingMode == KM_TEXTUREGOURAUD) &&
            first->FilterMode == KM_TRILINEAR_A &&
            first->SRCBlendingMode == KM_ONE &&
            first->DSTBlendingMode == KM_ZERO && first->bSRCSel == FALSE &&
            first->bDSTSel == FALSE) {
            if (!second) {
                goto no_second;
            }
            if (!(second->ListType == KM_TRANS_POLYGON &&
                  (second->ShadingMode == KM_TEXTUREFLAT ||
                   second->ShadingMode == KM_TEXTUREGOURAUD) &&
                  second->FilterMode == KM_TRILINEAR_B &&
                  second->SRCBlendingMode == KM_ONE &&
                  second->DSTBlendingMode == KM_ONE &&
                  second->bSRCSel == FALSE && second->bDSTSel == FALSE)) {
                *pPass = pass + 2;
                return KMU_PASS_ERROR_TRILINEAR_SETTING;
            }
        }
        if (first->ListType == KM_TRANS_POLYGON &&
            (first->ShadingMode == KM_TEXTUREFLAT ||
             first->ShadingMode == KM_TEXTUREGOURAUD) &&
            first->FilterMode == KM_TRILINEAR_A &&
            first->SRCBlendingMode == KM_ONE &&
            first->DSTBlendingMode == KM_ZERO && first->bSRCSel == FALSE &&
            first->bDSTSel == TRUE) {
            if (!second) {
                goto no_second;
            }
            if (!(second->ListType == KM_TRANS_POLYGON &&
                  (second->ShadingMode == KM_TEXTUREFLAT ||
                   second->ShadingMode == KM_TEXTUREGOURAUD) &&
                  second->FilterMode == KM_TRILINEAR_B &&
                  second->SRCBlendingMode == KM_ONE &&
                  second->DSTBlendingMode == KM_ONE &&
                  second->bSRCSel == FALSE && second->bDSTSel == TRUE)) {
                *pPass = pass + 2;
                return KMU_PASS_ERROR_TRILINEAR_SETTING;
            }
            if (!third) {
                goto no_third;
            }
            if (!(third->ListType == KM_TRANS_POLYGON &&
                  (third->ShadingMode == KM_TEXTUREFLAT ||
                   third->ShadingMode == KM_TEXTUREGOURAUD) &&
                  third->FilterMode == KM_TRILINEAR_B &&
                  third->bSRCSel == TRUE && third->bDSTSel == FALSE)) {
                *pPass = pass + 3;
                return KMU_PASS_ERROR_TRILINEAR_SETTING;
            }
        }
    }
    goto valid;
no_third:
    *pPass = pass + 3;
    return KMU_PASS_ERROR_VERTEXCONTEXT;
no_second:
    *pPass = pass + 2;
    return KMU_PASS_ERROR_VERTEXCONTEXT;
valid:
    return KMU_PASS_OK;
}

/* a sprite on a CLX chip must be flat shaded with a packed color. with a
 * texture it must have 16-bit UVs too */
static KMUPASSSTATUS check_sprite(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                  PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];
    KMINT32 value;

    if ((pass_target == KMU_TARGET_CLX1 || pass_target == KMU_TARGET_CLX2) &&
        context->ParamType == KM_SPRITE) {
        if ((value = context->ShadingMode) != KM_NOTEXTUREFLAT &&
            value != KM_TEXTUREFLAT) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_SPRITE_SETTING;
        }
        if (context->ShadingMode == KM_TEXTUREFLAT &&
            (context->ColorType != KM_PACKEDCOLOR ||
             context->UVFormat != KM_16BITUV)) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_SPRITE_SETTING;
        }
        if (context->ShadingMode == KM_NOTEXTUREFLAT &&
            context->ColorType != KM_PACKEDCOLOR) {
            *pPass = pass + 1;
            return KMU_PASS_ERROR_SPRITE_SETTING;
        }
    }
    return KMU_PASS_OK;
}

/* a pass in the opaque list must blend KM_ONE with KM_ZERO */
static KMUPASSSTATUS check_blending(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                    PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];

    if (context->ListType == KM_OPAQUE_POLYGON &&
        (context->SRCBlendingMode != KM_ONE ||
         context->DSTBlendingMode != KM_ZERO)) {
        *pPass = pass + 1;
        return KMU_PASS_ERROR_BLENDINGMODE_SETTING;
    }
    return KMU_PASS_OK;
}

/* a modifier volume's ModifierInstruction must be a KM_MODIFIER_ value */
static KMUPASSSTATUS check_modifier(PPKMVERTEXCONTEXT table, KMUINT32 pass,
                                    PKMUINT32 pPass)
{
    PKMVERTEXCONTEXT context = table[pass];
    KMDWORD value;

    if (context->ParamType == KM_MODIFIERVOLUME) {
        /* KM_MODIFIER_INCLUDE_FIRST_POLY and KM_MODIFIER_EXCLUDE_FIRST_POLY
         * have KM_MODIFIER_NORMAL_POLY's value, so their tests repeat the
         * first */
        /* NOLINTBEGIN(misc-redundant-expression) */
        if ((value = context->ModifierInstruction) != KM_MODIFIER_NORMAL_POLY &&
            value != KM_MODIFIER_INCLUDE_FIRST_POLY &&
            value != KM_MODIFIER_EXCLUDE_FIRST_POLY &&
            value != KM_MODIFIER_INCLUDE_LAST_POLY &&
            value != KM_MODIFIER_EXCLUDE_LAST_POLY) {
            /* NOLINTEND(misc-redundant-expression) */
            *pPass = pass + 1;
            return KMU_PASS_ERROR_MODIFIER_SETTING;
        }
    }
    return KMU_PASS_OK;
}

/* the number of passes the context draws in: two for a trilinear filter's
 * opaque first pass, three for a translucent one, and otherwise one */
static KMUINT32 trilinear_passes(PKMVERTEXCONTEXT context)
{
    KMUINT32 count = 1;

    if (context->ListType == KM_OPAQUE_POLYGON &&
        (context->ShadingMode == KM_TEXTUREFLAT ||
         context->ShadingMode == KM_TEXTUREGOURAUD) &&
        context->FilterMode == KM_TRILINEAR_A &&
        context->SRCBlendingMode == KM_ONE &&
        context->DSTBlendingMode == KM_ZERO && context->bSRCSel == FALSE &&
        context->bDSTSel == FALSE) {
        count = 2;
    }
    if (context->ListType == KM_TRANS_POLYGON &&
        (context->ShadingMode == KM_TEXTUREFLAT ||
         context->ShadingMode == KM_TEXTUREGOURAUD) &&
        context->FilterMode == KM_TRILINEAR_A &&
        context->SRCBlendingMode == KM_ONE &&
        context->DSTBlendingMode == KM_ZERO && context->bSRCSel == FALSE &&
        context->bDSTSel == TRUE) {
        count = 3;
    }
    return count;
}

/* when table[0] is a trilinear filter's first pass, give the passes after it
 * their own settings. each gets its ListType, FilterMode, blending modes,
 * bSRCSel and bDSTSel */
static void trilinear_fill(PPKMVERTEXCONTEXT table)
{
    PKMVERTEXCONTEXT first = table[0];
    PKMVERTEXCONTEXT second = table[1];
    PKMVERTEXCONTEXT third = table[2];

    if (first->ListType == KM_OPAQUE_POLYGON &&
        (first->ShadingMode == KM_TEXTUREFLAT ||
         first->ShadingMode == KM_TEXTUREGOURAUD) &&
        first->FilterMode == KM_TRILINEAR_A &&
        first->SRCBlendingMode == KM_ONE && first->DSTBlendingMode == KM_ZERO &&
        first->bSRCSel == FALSE && first->bDSTSel == FALSE) {
        second->ListType = KM_TRANS_POLYGON;
        second->FilterMode = KM_TRILINEAR_B;
        second->SRCBlendingMode = KM_ONE;
        second->DSTBlendingMode = KM_ONE;
        second->bSRCSel = FALSE;
        second->bDSTSel = FALSE;
    }
    if (first->ListType == KM_TRANS_POLYGON &&
        (first->ShadingMode == KM_TEXTUREFLAT ||
         first->ShadingMode == KM_TEXTUREGOURAUD) &&
        first->FilterMode == KM_TRILINEAR_A &&
        first->SRCBlendingMode == KM_ONE && first->DSTBlendingMode == KM_ZERO &&
        first->bSRCSel == FALSE && first->bDSTSel == TRUE) {
        second->ListType = KM_TRANS_POLYGON;
        second->FilterMode = KM_TRILINEAR_B;
        second->SRCBlendingMode = KM_ONE;
        second->DSTBlendingMode = KM_ONE;
        second->bSRCSel = FALSE;
        second->bDSTSel = TRUE;
        third->ListType = KM_TRANS_POLYGON;
        third->FilterMode = KM_TRILINEAR_B;
        third->SRCBlendingMode = KM_SRCALPHA;
        third->DSTBlendingMode = KM_INVSRCALPHA;
        third->bSRCSel = TRUE;
        third->bDSTSel = FALSE;
    }
}

/* the level of the shorter of width and height, which indexes mip_offset. only
 * a power of two from 1 to 1024 has one. any other side gives 3, the level of
 * 8 texels */
static int mip_level(int width, int height)
{
    if (width >= height) {
        width = height;
    }
    switch (width) {
    case KM_MAPSIZE_1:
        return 0;
    case KM_MAPSIZE_2:
        return 1;
    case KM_MAPSIZE_4:
        return 2;
    case KM_MAPSIZE_8:
        return 3;
    case KM_MAPSIZE_16:
        return 4;
    case KM_MAPSIZE_32:
        return 5;
    case KM_MAPSIZE_64:
        return 6;
    case KM_MAPSIZE_128:
        return 7;
    case KM_MAPSIZE_256:
        return 8;
    case KM_MAPSIZE_512:
        return 9;
    case KM_MAPSIZE_1024:
        return 10;
    default:
        return 3;
    }
}

/* write a size by size texture and its mipmaps to output, each level twiddled
 * at its mip_offset. the levels go from the full size down to 1 by 1. halve
 * makes each from the one before, in place over input. when dither is set, each
 * level is dithered before it is twiddled */
static void make_mipmaps(PKMDWORD output, PKMDWORD input, KMBOOLEAN dither,
                         int size, KMDWORD format)
{
    int level = mip_level(size, size);

    if (dither) {
        dither_texels((struct texel *)input, size, size, format);
    }
    twiddle((KMWORD *)((KMBYTE *)output + mip_offset[level]),
            (struct texel *)input, size, format);
    --level;
    do {
        halve((struct texel *)input, size, size);
        size = size >> 1;
        if (dither) {
            dither_texels((struct texel *)input, size, size, format);
        }
        twiddle((KMWORD *)((KMBYTE *)output + mip_offset[level]),
                (struct texel *)input, size, format);
    } while (--level >= 0);
}

/* the 3-bit code whose value is nearest to value's low byte, ties going up.
 * a code below 4 stands for 32 times itself. a code from 4 up stands for 31
 * more than that. its one call, in dither_texels, never runs */
static int nearest_3_bits(int value)
{
    int sample = (KMBYTE)value;

    if (sample < 128) {
        value = 3;
    } else {
        value = 4;
    }
    if (sample < 112) {
        value = (sample + 16) >> 5;
    }
    if (sample > 143) {
        value = (sample - 15) >> 5;
    }
    return value;
}

/* error_6, error_5 and error_4 give a channel's error at 6, 5 or 4 bits, for
 * dither_texels to spread. twiddle keeps only that many top bits of the
 * channel. the values that share those bits make a step, and the step stands
 * for one value in it. the error is the value less the one its step stands
 * for, and so can be negative. at 6 and 5 bits a step stands for its middle
 * value. at 4 bits it stands for the value 4 into the step below 128. from 128
 * up it stands for the value 12 into the step */
static int error_6(int value)
{
    return value - ((value & 0xfc) | 2);
}

static int error_5(int value)
{
    return value - ((value & 0xf8) | 4);
}

static int error_4(int value)
{
    return value - ((value & 0xf0) | ((value >> 4) & 8) | 4);
}

/* dither the width by height texels in place, for twiddle to pack into format.
 * red, green and blue each take the error passed to their texel. the sum is
 * clamped to 0 through 255. the channel's own error at format's bits is then
 * passed on. three eighths go to the next texel, and three eighths to the
 * texel below. the rest goes to the texel diagonally below and right. the
 * texel after a row's last is the next row's first. a texture 1 texel wide or
 * high is left as it is.
 *
 * the ALPHA slots carry an error too, though its share is worked out from
 * blue's error. no texel takes it, and alpha comes out as it went in */
static void dither_texels(struct texel *texels, int width, int height,
                          KMDWORD format)
{
    int red;
    int green;
    int blue;
    int alpha;
    int share;
    /* the error the texel before passes on: right to this texel, and
     * below_right to the texel below this one */
    int right[CHANNELS];
    int below_right[CHANNELS];
    /* the error each texel of the next row takes from this row, by column */
    int below[KM_MAPSIZE_1024][CHANNELS];
    int *carried;
    int x;
    int y;
    struct texel *texel;

    if (width == 1 || height == 1) {
        return;
    }
    carried = below[0];
    for (x = width; x; --x) {
        carried[RED] = 0;
        carried[GREEN] = 0;
        carried[BLUE] = 0;
        carried[ALPHA] = 0;
        carried += CHANNELS;
    }
    right[RED] = 0;
    right[GREEN] = 0;
    right[BLUE] = 0;
    right[ALPHA] = 0;
    below_right[RED] = 0;
    below_right[GREEN] = 0;
    below_right[BLUE] = 0;
    below_right[ALPHA] = 0;
    texel = texels;
    for (y = height; y; --y) {
        carried = below[0];
        for (x = width; x; --x) {
            red = texel->red + carried[RED] + right[RED];
            green = texel->green + carried[GREEN] + right[GREEN];
            blue = texel->blue + carried[BLUE] + right[BLUE];
            alpha = texel->alpha;
            /* NOLINTBEGIN(readability-avoid-nested-conditional-operator) */
            red = red < 0 ? 0 : (red > 255 ? 255 : red);
            green = green < 0 ? 0 : (green > 255 ? 255 : green);
            blue = blue < 0 ? 0 : (blue > 255 ? 255 : blue);
            alpha = alpha < 0 ? 0 : (alpha > 255 ? 255 : alpha);
            /* NOLINTEND(readability-avoid-nested-conditional-operator) */
            texel->red = red;
            texel->green = green;
            texel->blue = blue;
            texel->alpha = alpha;
            if (format == KM_PIXELFORMAT_RGB565) {
                red = error_5(red);
                green = error_6(green);
                blue = error_5(blue);
                alpha = 0;
            } else if (format == KM_PIXELFORMAT_ARGB4444) {
                red = error_4(red);
                green = error_4(green);
                blue = error_4(blue);
                alpha = error_4(alpha);
            } else if (format == KM_PIXELFORMAT_ARGB1555) {
                red = error_5(red);
                green = error_5(green);
                blue = error_5(blue);
            }
            share = ((red * 3) + 4) >> 3;
            right[RED] = share;
            carried[RED] = below_right[RED] + share;
            below_right[RED] = red - (share * 2);
            share = ((green * 3) + 4) >> 3;
            right[GREEN] = share;
            carried[GREEN] = below_right[GREEN] + share;
            below_right[GREEN] = green - (share * 2);
            share = ((blue * 3) + 4) >> 3;
            right[BLUE] = share;
            carried[BLUE] = below_right[BLUE] + share;
            below_right[BLUE] = blue - (share * 2);
            share = ((blue * 3) + 4) >> 3;
            right[ALPHA] = share;
            carried[ALPHA] = below_right[ALPHA] + share;
            below_right[ALPHA] = alpha - (share * 2);
            ++texel;
            carried += CHANNELS;
        }
    }
    if (0) {
        nearest_3_bits(0);
    }
}

/* the bits of a twiddled index that hold a texel's column, and its row */
#define COLUMN_BITS 0xaaaaaaaa
#define ROW_BITS 0x55555555
/* adding COLUMN_STEP steps a column held in COLUMN_BITS by 1, and ROW_STEP a
 * row held in ROW_BITS. each step is the other's bits, all set, plus 1. the
 * set bits carry the 1 across them, and masking with COLUMN_BITS or ROW_BITS
 * then clears them */
#define COLUMN_STEP 0x55555556
#define ROW_STEP 0xaaaaaaab

/* pack each texel of the size by size input into format. each goes to output
 * at its twiddled index, which interleaves the bits of its row and column. row
 * and column are kept in ROW_BITS and COLUMN_BITS, ready to be ORed */
static void twiddle(KMWORD *output, struct texel *input, int size,
                    KMDWORD format)
{
    struct texel *row_start = input;
    int column;
    int row = 0;
    int x;
    int y;
    int value;

    for (y = size; y; --y) {
        column = 0;
        input = row_start;
        for (x = size; x; --x) {
            if (format == KM_PIXELFORMAT_RGB565) {
                value = (input->red & 0xf8) << 8;
                value |= (input->green & 0xfc) << 3;
                value |= input->blue >> 3;
            } else if (format == KM_PIXELFORMAT_ARGB4444) {
                value = (input->alpha & 0xf0) << 8;
                value |= (input->red & 0xf0) << 4;
                value |= input->green & 0xf0;
                value |= input->blue >> 4;
#ifdef NONMATCHING
            } else {
                /* KM_PIXELFORMAT_ARGB1555, the only other format
                 * kmuCreateTwiddledTexture passes */
#else
            } else if (format == KM_PIXELFORMAT_ARGB1555) {
#endif
                value = (input->alpha & 0x80) << 8;
                value |= (input->red & 0xf8) << 7;
                value |= (input->green & 0xf8) << 2;
                value |= input->blue >> 3;
            }
            output[row | column] = value;
            ++input;
            column = (column + COLUMN_STEP) & COLUMN_BITS;
        }
        row_start += size;
        row = (row + ROW_STEP) & ROW_BITS;
    }
}

/* a 36th of a channel's sum, taken as sum * 57 / 2048. 36 is the total of
 * filter_row's weights. filter_row's sums run from 0 to 9180. for each, the
 * result is sum / 36 rounded down, or 1 more */
#define APPROX_36TH(sum) (((sum) * 57) >> 11)

/* make one row of the next level: width texels in output, from four rows of
 * 2 * width. output[k] is the weighted mean of columns 2k - 1 to 2k + 2 of the
 * four rows. the weights are 1, 2, 2 and 1 across the columns, and the same
 * down row0 to row3. a column past either end of a row wraps to the other end.
 * APPROX_36TH divides each channel's sum by the weights' total */
static void filter_row(struct texel *row0, struct texel *row1,
                       struct texel *row2, struct texel *row3,
                       struct texel *output, int width)
{
    struct column_sum left;
    struct column_sum right;
    struct column_sum first_right;
    struct column_sum first_left;
    struct texel *l0;
    struct texel *l1;
    struct texel *l2;
    struct texel *l3;
    struct texel *r0;
    struct texel *r1;
    struct texel *r2;
    struct texel *r3;
    int n;
    int sum;

    left.red = (l0 = row0 + ((2 * width) - 1))->red +
               ((l1 = row1 + ((2 * width) - 1))->red * 2) +
               ((l2 = row2 + ((2 * width) - 1))->red * 2) +
               (l3 = row3 + ((2 * width) - 1))->red;
    left.green = l0->green + (l1->green * 2) + (l2->green * 2) + l3->green;
    left.blue = l0->blue + (l1->blue * 2) + (l2->blue * 2) + l3->blue;
    left.alpha = l0->alpha + (l1->alpha * 2) + (l2->alpha * 2) + l3->alpha;
    right.red = row0->red + (row1->red * 2) + (row2->red * 2) + row3->red;
    right.green =
        row0->green + (row1->green * 2) + (row2->green * 2) + row3->green;
    right.blue = row0->blue + (row1->blue * 2) + (row2->blue * 2) + row3->blue;
    right.alpha =
        row0->alpha + (row1->alpha * 2) + (row2->alpha * 2) + row3->alpha;
    first_right = right;
    first_left = left;
    for (n = width - 1; n; --n) {
        sum = left.red + (2 * right.red);
        left.red = (l0 = row0 + 1)->red + ((l1 = row1 + 1)->red * 2) +
                   ((l2 = row2 + 1)->red * 2) + (l3 = row3 + 1)->red;
        right.red = (r0 = row0 + 2)->red + ((r1 = row1 + 2)->red * 2) +
                    ((r2 = row2 + 2)->red * 2) + (r3 = row3 + 2)->red;
        sum += (2 * left.red) + right.red;
        output->red = APPROX_36TH(sum);
        sum = left.green + (2 * right.green);
        left.green = l0->green + (l1->green * 2) + (l2->green * 2) + l3->green;
        right.green = r0->green + (r1->green * 2) + (r2->green * 2) + r3->green;
        sum += (2 * left.green) + right.green;
        output->green = APPROX_36TH(sum);
        sum = left.blue + (2 * right.blue);
        left.blue = l0->blue + (l1->blue * 2) + (l2->blue * 2) + l3->blue;
        right.blue = r0->blue + (r1->blue * 2) + (r2->blue * 2) + r3->blue;
        sum += (2 * left.blue) + right.blue;
        output->blue = APPROX_36TH(sum);
        sum = left.alpha + (2 * right.alpha);
        left.alpha = l0->alpha + (l1->alpha * 2) + (l2->alpha * 2) + l3->alpha;
        right.alpha = r0->alpha + (r1->alpha * 2) + (r2->alpha * 2) + r3->alpha;
        sum += (2 * left.alpha) + right.alpha;
        output->alpha = APPROX_36TH(sum);
        ++output;
        row0 += 2;
        row1 += 2;
        row2 += 2;
        row3 += 2;
    }
    sum = left.red + (2 * right.red) + (2 * first_left.red) + first_right.red;
    output->red = APPROX_36TH(sum);
    sum = left.green + (2 * right.green) + (2 * first_left.green) +
          first_right.green;
    output->green = APPROX_36TH(sum);
    sum =
        left.blue + (2 * right.blue) + (2 * first_left.blue) + first_right.blue;
    output->blue = APPROX_36TH(sum);
    sum = left.alpha + (2 * right.alpha) + (2 * first_left.alpha) +
          first_right.alpha;
    output->alpha = APPROX_36TH(sum);
}

/* halve the width by height texels in place. the next level, width / 2 by
 * height / 2, takes the start of texels. filter_row makes output row r from
 * rows 2r - 1 to 2r + 2. the last output row's fourth row is row 0, taken from
 * first_row. that copy is made before the output overwrites the row */
static void halve(struct texel *texels, int width, int height)
{
    struct texel first_row[KM_MAPSIZE_1024];
    int n;
    int columns;
    int rows;
    int half_columns;
    int half_rows;
    struct texel *above;
    struct texel *middle;
    struct texel *below;
    struct texel *next;
    struct texel *output;

    columns = width;
    half_columns = columns / 2;
    rows = height;
    half_rows = rows / 2;
    {
        struct texel *from = texels;
        struct texel *to = first_row;

        for (n = columns; n; --n) {
            *to = *from;
            ++from;
            ++to;
        }
    }
    output = texels;
    /* @bug the last row's offset in texels is added in 2-byte words, and a
     * texel is 4 bytes. so above starts half a row into row rows / 2 - 1, not
     * at the last row */
    above = (struct texel *)((KMWORD *)texels + ((rows - 1) * columns));
    middle = texels;
    for (n = half_rows - 1; n; --n) {
        below = middle + columns;
        next = middle + (columns * 2);
        filter_row(above, middle, below, next, output, half_columns);
        above = below;
        middle = next;
        output += half_columns;
    }
    below = middle + columns;
    next = first_row;
    filter_row(above, middle, below, next, output, half_columns);
}
