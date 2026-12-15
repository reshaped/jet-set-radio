/* Kamui's global render settings */
#include <kamui.h>
#include <sg_xpt.h>

/* the video chip's registers, as offsets into its register block */
#define BORDER_COLOR 0x040
#define FB_READ_CONTROL 0x044
#define FB_WRITE_CONTROL 0x048
#define FB_READ_SIZE 0x05c
#define CULL_VALUE 0x078
#define FOG_TABLE_COLOR 0x0b0
#define FOG_VERTEX_COLOR 0x0b4
#define FOG_DENSITY 0x0b8
#define FOG_CLAMP_MAX 0x0bc
#define FOG_CLAMP_MIN 0x0c0
#define GUN_POSITION 0x0c4
#define PALETTE_FORMAT 0x108
#define FOG_TABLE 0x200
#define PALETTE 0x1000

/* FB_WRITE_CONTROL's alpha threshold, bits 16 to 23, and the largest
 * threshold, all 8 of its bits set */
#define ALPHA_THRESHOLD 0x00ff0000
#define THRESHOLD_MAX 0xff
/* a negative threshold's sign bit, and the bits of a threshold above
 * THRESHOLD_MAX */
#define THRESHOLD_SIGN 0x80000000
#define THRESHOLD_ABOVE 0x7fffff00

/* the largest clip coordinate, in pixels */
#define CLIP_MAX 2047

/* the bits a KM_PALETTE_ value can set */
#define PALETTE_FORMAT_BITS 3

/* the bits of the background packet's ISP word that kmSetBackGroundPlane
 * keeps. it clears the low 20 */
#define PLANE_ISP_KEPT 0xfff00000

/* GUN_POSITION's fields, each GUN_COORD wide: the horizontal position in its
 * low bits, and the vertical from bit GUN_V_SHIFT */
#define GUN_COORD 0x3ff
#define GUN_V_SHIFT 16

/* a float's bits but its sign */
#define FLOAT_MAGNITUDE 0x7fffffff

/* clamp nThreshold from 0 to THRESHOLD_MAX and keep it in alpha_threshold.
 * fb_write_control then has ALPHA_THRESHOLD cleared and nThreshold ORed in from
 * bit 15, and goes to FB_WRITE_CONTROL. kmSetAlphaThreshold returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmSetAlphaThreshold(KMINT32 nThreshold)
{
    KMDWORD control;

    if (nThreshold & THRESHOLD_SIGN) {
        nThreshold = 0;
    }
    if (nThreshold & THRESHOLD_ABOVE) {
        nThreshold = THRESHOLD_MAX;
    }
    kmiDeviceExtension.alpha_threshold = nThreshold;
    control = kmiDeviceExtension.fb_write_control & ~ALPHA_THRESHOLD;
    /* @bug the shift is one short of ALPHA_THRESHOLD's bit 16. the field gets
     * half the threshold, and an odd one sets bit 15, which this call never
     * clears */
    control |= (nThreshold & THRESHOLD_MAX) << 15;
    kmiDeviceExtension.fb_write_control = control;
    kmiWriteRegister(FB_WRITE_CONTROL, control);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetCullingRegister(KMFLOAT fCullVal)
{
    union {
        KMFLOAT f;
        KMDWORD d;
    } bits;

    bits.f = fCullVal;
    kmiWriteRegister(CULL_VALUE, *(KMDWORD *)&bits & FLOAT_MAGNITUDE);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetColorClampValue(KMPACKEDARGB MaxVal, KMPACKEDARGB MinVal)
{
    kmiWriteRegister(FOG_CLAMP_MAX, MaxVal.dwPacked);
    kmiWriteRegister(FOG_CLAMP_MIN, MinVal.dwPacked);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetFogTableColor(KMPACKEDARGB FogTableColor)
{
    kmiWriteRegister(FOG_TABLE_COLOR, FogTableColor.dwPacked);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetFogVertexColor(KMPACKEDARGB FogVertexColor)
{
    kmiWriteRegister(FOG_VERTEX_COLOR, FogVertexColor.dwPacked);
    return KMSTATUS_SUCCESS;
}

/* a density's byte is 255 times it, truncated. entry i of FOG_TABLE has
 * density i in its high byte, and i + 1 in its low. the last entry has its own
 * density in both */
/* NOLINTNEXTLINE(readability-non-const-parameter) */
KMSTATUS kmSetFogTable(PKMFLOAT pfFogTable)
{
    int i;
    KMDWORD next;
    KMDWORD density;
    KMDWORD entry;

    i = KM_FOG_ENTRY;
    density = (KMINT32)(pfFogTable[i - 1] * 255.0F) & 0xff;
    do {
        --i;
        next = density;
        density = (KMINT32)(pfFogTable[i] * 255.0F) & 0xff;
        entry = (next | (density << 8)) & 0xffff;
        kmiWriteRegister(FOG_TABLE + (i * 4), entry);
    } while (i != 0);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetFogDensity(KMDWORD fogDensity)
{
    kmiWriteRegister(FOG_DENSITY, fogDensity);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetPaletteMode(KMINT32 Palettemode)
{
    KMSTATUS status = KMSTATUS_SUCCESS;

    if (Palettemode & ~PALETTE_FORMAT_BITS) {
    } else {
        kmiDeviceExtension.palette_mode = Palettemode;
        kmiWriteRegister(PALETTE_FORMAT, Palettemode);
    }
    return status;
}

KMSTATUS kmSetPaletteData(PKMPALETTEDATA pPaletteTable)
{
    int i;
    int count = KM_PALETTE_ENTRY;

    for (i = 0; i < count; i++) {
        kmiWriteRegister(PALETTE + (i * 4), pPaletteTable->dwPaletteData[i]);
    }
    return KMSTATUS_SUCCESS;
}

/* write DataSize palette entries from PaletteEntry on, each from the same index
 * of pPaletteTable->dwPaletteData. it returns KMSTATUS_SUCCESS */
KMSTATUS kmSetPaletteBankData(KMINT32 PaletteEntry, KMINT32 DataSize,
                              PKMPALETTEDATA pPaletteTable)
{
    int i;
    KMDWORD reg;
    KMDWORD *color;
    int end;

    DataSize += PaletteEntry;
    /* @bug a range past KM_PALETTE_ENTRY ends at KM_PALETTE_ENTRY - 1,
     * exclusive, so the last entry goes unwritten. only a range that ends
     * exactly at KM_PALETTE_ENTRY writes it */
    end = DataSize > KM_PALETTE_ENTRY ? KM_PALETTE_ENTRY - 1 : DataSize;
    i = PaletteEntry;
    reg = PALETTE + (PaletteEntry * 4);
    color = &pPaletteTable->dwPaletteData[PaletteEntry];
    if (i < end) {
        do {
            kmiWriteRegister(reg, *color);
            color++;
            i++;
            reg += 4;
        } while (i < end);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetBorderColor(KMPACKEDARGB BorderColor)
{
    kmiWriteRegister(BORDER_COLOR, BorderColor.dwPacked);
    return KMSTATUS_SUCCESS;
}

/* a color's four floats, each from 0 to 1, as the bytes of a word, alpha
 * highest. each byte is 255 times its float, truncated. none is masked to its
 * byte. the alpha is shifted as a KMINT32, so it reaches the sign bit */
#define PACK_ARGB(a, r, g, b)                                                  \
    ((KMDWORD)(((KMINT32)((a) * 255.0F) << 24) |                               \
               ((KMINT32)((r) * 255.0F) << 16) |                               \
               ((KMINT32)((g) * 255.0F) << 8) | (KMINT32)((b) * 255.0F)))

KMSTATUS kmSetBackGroundRenderState(PKMVERTEXCONTEXT pVertexContext)
{
    kmiDeviceExtension.background_base_color = PACK_ARGB(
        pVertexContext->fFaceColorAlpha, pVertexContext->fFaceColorRed,
        pVertexContext->fFaceColorGreen, pVertexContext->fFaceColorBlue);
    kmiDeviceExtension.background_offset_color = PACK_ARGB(
        pVertexContext->fOffsetColorAlpha, pVertexContext->fOffsetColorRed,
        pVertexContext->fOffsetColorGreen, pVertexContext->fOffsetColorBlue);
    kmiDeviceExtension.background_isp = pVertexContext->ISPPARAMBUFFER;
    kmiDeviceExtension.background_tsp = pVertexContext->TSPPARAMBUFFER;
    kmiDeviceExtension.background_texture = pVertexContext->TexturePARAMBUFFER;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetBackGroundPlane(PVOID pVertex[3], KMVERTEXTYPE VertexType,
                              KMINT32 StructSize)
{
    KMSTATUS status;

    status = kmiBackGroundPlaneFuncs[VertexType](pVertex);
    kmiDeviceExtension.background_packet[0] &= PLANE_ISP_KEPT;
    return status;
}

/* turn automatic sorting of translucent polygons on or off, as fEnable says.
 * presort holds the opposite. a change marks both banks' region arrays stale */
KMSTATUS kmSetAutoSortMode(KMBOOLEAN fEnable)
{
    KMSTATUS status;

    if (kmiDeviceExtension.presort == fEnable) {
        kmiDeviceExtension.regions_stale = BOTH_BANKS;
        if (fEnable == TRUE) {
            kmiDeviceExtension.presort = FALSE;
        } else {
            kmiDeviceExtension.presort = TRUE;
        }
    }
#ifdef NONMATCHING
    status = KMSTATUS_SUCCESS;
#endif
    /* @bug the original returns a status nothing has set. the port returns
     * KMSTATUS_SUCCESS */
    /* NOLINTNEXTLINE(clang-diagnostic-uninitialized) */
    return status;
}

KMSTATUS kmSetGlobalClipping(KMINT32 nWidth, KMINT32 nHeight)
{
    kmiDeviceExtension.global_clip = TRUE;
    kmiDeviceExtension.global_clip_width = nWidth;
    kmiDeviceExtension.global_clip_height = nHeight;
    kmiDeviceExtension.regions_stale = BOTH_BANKS;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetPixelClipping(KMINT32 Xmin, KMINT32 Ymin, KMINT32 Xmax,
                            KMINT32 Ymax)
{
    KMDWORD clip;

    if (Xmin > Xmax) {
        return KMSTATUS_INVALID_PARAMETER;
    }
    if (Ymin > Ymax) {
        return KMSTATUS_INVALID_PARAMETER;
    }
    if (Xmax > CLIP_MAX) {
        Xmax = CLIP_MAX;
    }
    if (Ymax > CLIP_MAX) {
        Ymax = CLIP_MAX;
    }
    if (kmiDeviceExtension.bpp == KM_DSPBPP_RGB888) {
        Xmin = (Xmin + 1) & ~1;
        Ymin = (Ymin + 1) & ~1;
        Xmax &= ~1;
        Ymax &= ~1;
    }
    clip = ((Xmax & CLIP_MAX) << CLIP_MAX_SHIFT) | (Xmin & CLIP_MAX);
    kmiDeviceExtension.fb_clip_x = clip;
    clip = ((Ymax & CLIP_MAX) << CLIP_MAX_SHIFT) | (Ymin & CLIP_MAX);
    kmiDeviceExtension.fb_clip_y = clip;
    return KMSTATUS_SUCCESS;
}

/* have each field's display read skip the lines KMADJUSTTYPE gives for Adjust,
 * at its top. skip_lines keeps the count. the lines read then lose the larger
 * of skip_lines and offset_y. pLine, unless null, gets skip_lines. it returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmSetUserClipLevelAdjust(KMADJUSTTYPE Adjust, PKMINT32 pLine)
{
    KMDWORD offset;
    KMDWORD size;
    KMDWORD lines;

    if (kmiDeviceExtension.level_adjust == KM_LEVEL_ADJUST_HALF) {
        offset = kmiDeviceExtension.skip_lines *
                 kmiDeviceExtension.fb_write_stride * 8;
        kmiDeviceExtension.field_offset[0] =
            kmiDeviceExtension.field_offset[0] - offset;
        kmiDeviceExtension.field_offset[1] =
            kmiDeviceExtension.field_offset[1] - offset;
    }
    switch (Adjust) {
    case KM_LEVEL_ADJUST_NORMAL:
        kmiDeviceExtension.skip_lines = 0;
        break;
    case KM_LEVEL_ADJUST_HALF:
        if (VGA_MODE == 1 ||
            (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480)) {
            kmiDeviceExtension.skip_lines = 16;
        } else {
            kmiDeviceExtension.skip_lines = 8;
        }
        offset = kmiDeviceExtension.skip_lines *
                 kmiDeviceExtension.fb_write_stride * 8;
        kmiDeviceExtension.field_offset[0] =
            kmiDeviceExtension.field_offset[0] + offset;
        kmiDeviceExtension.field_offset[1] =
            kmiDeviceExtension.field_offset[1] + offset;
        break;
    }
    size = kmiDeviceExtension.fb_read_size & ~(READ_LINES << READ_LINES_SHIFT);
    lines = kmiDeviceExtension.fb_lines;
    if (kmiDeviceExtension.skip_lines < kmiDeviceExtension.offset_y) {
        lines -= kmiDeviceExtension.offset_y;
    } else {
        lines -= kmiDeviceExtension.skip_lines;
    }
    if (lines + kmiDeviceExtension.offset_y > kmiDeviceExtension.fb_lines) {
        lines = kmiDeviceExtension.fb_lines - kmiDeviceExtension.skip_lines;
    }
    /* lines is unsigned, so it wraps when skip_lines or offset_y is above
     * fb_lines. fb_lines then takes the wrapped count. FB_READ_SIZE takes only
     * the count's READ_LINES bits */
    if (kmiDeviceExtension.fb_lines < lines) {
        kmiDeviceExtension.fb_lines = lines;
    }
    kmiDeviceExtension.fb_read_size =
        size | ((lines & READ_LINES) << READ_LINES_SHIFT);
    /* frame buffer reads are stopped while the read size changes */
    kmiWriteRegister(FB_READ_CONTROL, 0);
    kmiWriteRegister(FB_READ_SIZE, kmiDeviceExtension.fb_read_size);
    kmiWriteRegister(FB_READ_CONTROL, kmiDeviceExtension.fb_read_control);
    kmiDeviceExtension.level_adjust = Adjust;
    if (pLine != NULL) {
        *pLine = kmiDeviceExtension.skip_lines;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetForwardClipping(KMFLOAT fDepth)
{
    return KMSTATUS_NOT_IMPLEMENTED;
}

KMSTATUS kmResetRenderer(void)
{
    kmiDiscardRenderPipeline();
    kmiResetBoard();
    return KMSTATUS_SUCCESS;
}

/* have both modifier lists share list kmModifier's object pointer blocks in
 * each region array entry. kmModifier must be KM_OPAQUE_MODIFIER or
 * KM_TRANS_MODIFIER: kmiCreateRegionArray takes any other odd type as
 * KM_TRANS_MODIFIER. for an even type, kmUseAnotherModifier turns the sharing
 * off and returns KMSTATUS_INVALID_LIST_TYPE. otherwise it returns
 * KMSTATUS_SUCCESS. either way both banks' region arrays are marked stale */
KMSTATUS kmUseAnotherModifier(KMINT32 kmModifier)
{
    KMSTATUS status = KMSTATUS_INVALID_LIST_TYPE;

    if (kmModifier & 1) {
        kmiDeviceExtension.another_modifier = TRUE;
        kmiDeviceExtension.another_modifier_list = kmModifier;
        status = KMSTATUS_SUCCESS;
    } else {
        kmiDeviceExtension.another_modifier = FALSE;
    }
    kmiDeviceExtension.regions_stale = BOTH_BANKS;
    return status;
}

KMSTATUS kmSetWaitVsyncCount(KMINT32 nCount)
{
    kmiDeviceExtension.vsync_wait = nCount - 1;
    return KMSTATUS_SUCCESS;
}

/* store where the light gun last detected the beam: *pHPos gets the horizontal
 * position, and *pVPos the vertical. it returns KMSTATUS_SUCCESS */
KMSTATUS kmGetGunTriggerPos(PKMDWORD pHPos, PKMDWORD pVPos)
{
    KMDWORD position;

    position = kmiReadRegister(GUN_POSITION);
    *pHPos = position & GUN_COORD;
    *pVPos = (position >> GUN_V_SHIFT) & GUN_COORD;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmQueryFinishLastTextureDMA(void)
{
    if (kmiDeviceExtension.frame_dma_wait == TRUE) {
        return KMSTATUS_SUCCESS;
    }
    if (kmiQueryFinishDMA(kmiDeviceExtension.frame_dma) == TRUE) {
        return KMSTATUS_SUCCESS;
    }
    return KMSTATUS_NOT_FINISH_DMA;
}
