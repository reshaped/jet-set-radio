/* Kamui's service calls: the vertex buffer's base, the internal metrics, the
 * timeouts, the YUV converter, the common modifier and the vertical filter */
#include <kamui.h>
#include <kmistat.h>
#include <sg_xpt.h>

/* the YUV converter's registers, as offsets into the video chip's register
 * block */
#define TA_YUV_BASE 0x148
#define TA_YUV_CONTROL 0x14c

/* TA_YUV_CONTROL's fields. the last macroblock column is in bits 0 to 5, and
 * the last row in bits 8 to 13. bit 16 selects a run of textures rather than
 * one, and bit 24 a 4:2:2 source rather than 4:2:0 */
#define YUV_LAST 0x3f
#define YUV_ROW_SHIFT 8
#define YUV_TEXTURES 0x00010000
#define YUV_422 0x01000000

/* the column and row fields for a grid of macroblocks across wide and down
 * high. each field holds its count less one */
#define YUV_SIZE(across, down)                                                 \
    ((((down) - 1) & YUV_LAST) << YUV_ROW_SHIFT | (((across) - 1) & YUV_LAST))

/* kmfSetVirticalFilterMode's registers, as offsets into the register block */
#define FB_READ_CONTROL 0x044
#define FB_READ_SIZE 0x05c
#define VIDEO_CONTROL 0x0e8
#define VIDEO_START_Y 0x0f0
#define SCALER_CONTROL 0x0f4
#define FB_READ_ENABLE 1 /* FB_READ_CONTROL's enable bit */
#define VIDEO_BLANK 8 /* VIDEO_CONTROL's blanking bit */
#define VERTICAL_SCALE 0xffff /* SCALER_CONTROL's vertical factor */

/* kmfSetVirticalFilterMode's modes. FILTER_TRUNCATE keeps only the vertical
 * factor's TRUNCATED_FACTOR bits. FILTER_KEEP keeps the factor as the display
 * mode set it. FILTER_NTSC takes the NTSC_FILTER_ values below, but only on a
 * 480-line NTSC display that isn't FLICKER_FREE. on any other display it acts
 * as FILTER_KEEP */
#define FILTER_TRUNCATE 0
#define FILTER_KEEP 1
#define FILTER_NTSC 2
#define TRUNCATED_FACTOR 0xff00 /* the factor's high byte */
/* FILTER_NTSC's vertical factor and the lines it moves each field's start
 * down. NTSC_FILTER_LINES is the lines each field reads, less one, as
 * READ_LINES counts them */
#define NTSC_FILTER_SCALE 0x471
#define NTSC_FILTER_START 12
#define NTSC_FILTER_LINES 214

/* the bits of an address or a length below a 32-byte unit of DMA. the common
 * modifier buffer goes to the tile accelerator by DMA. kmiDMAtoTARequest rounds
 * a source and a length up to a multiple of the unit */
#define TRANSFER_MASK (TRANSFER_UNIT - 1)

KMSTATUS kmfSetVertexBufferBaseAddress(KMDWORD dwBaseAddress,
                                       KMDWORD dwVertexBufferSize)
{
    kmiDeviceExtension.vertex_base = dwBaseAddress;
    kmiDeviceExtension.vertex_size = dwVertexBufferSize;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmfGetInternalSystemMetrics(PKMISYSTEMMETRICS pSystemMetrics)
{
    int i;

    for (i = 0; i < 2; i++) {
        pSystemMetrics->NativeParams[1 - i].NativeITPBase =
            kmiDeviceExtension.ta_bank[i].isp_base;
        pSystemMetrics->NativeParams[1 - i].NativeOBJBase =
            kmiDeviceExtension.ta_bank[i].ol_base;
        pSystemMetrics->NativeParams[1 - i].NativeRegBase =
            kmiDeviceExtension.ta_bank[i].region_base;
        pSystemMetrics->NativeParams[1 - i].NativeITPLimit =
            kmiDeviceExtension.ta_bank[i].isp_limit;
        pSystemMetrics->NativeParams[1 - i].NativeOBJLimit =
            kmiDeviceExtension.ta_bank[i].ol_limit;
        pSystemMetrics->NativeParams[1 - i].NativeLastITPCurrent =
            kmiIntStatisticData.isp_current[i];
        pSystemMetrics->FBParams.FBLineStride[1 - i] =
            kmiDeviceExtension.field_offset[i];
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        pSystemMetrics->FBParams.FBStartAddr[0] =
            kmiDeviceExtension.fb_start[kmiDeviceExtension.write_slot & 1];
        pSystemMetrics->FBParams.FBStartAddr[1] =
            kmiDeviceExtension
                .fb_start[1 - (kmiDeviceExtension.write_slot & 1)];
    } else {
        pSystemMetrics->FBParams.FBStartAddr[1] =
            kmiDeviceExtension.fb_start[kmiDeviceExtension.write_slot & 1];
        pSystemMetrics->FBParams.FBStartAddr[0] =
            kmiDeviceExtension
                .fb_start[1 - (kmiDeviceExtension.write_slot & 1)];
    }
    pSystemMetrics->FBParams.XClip = kmiDeviceExtension.fb_clip_x;
    pSystemMetrics->FBParams.YClip = kmiDeviceExtension.fb_clip_y;
    pSystemMetrics->RenderTimeOutCount = kmiIntStatisticData.render_timeouts;
    pSystemMetrics->VertexTimeOutCount = kmiIntStatisticData.ta_timeouts;
    pSystemMetrics->OBJOverflowCount = kmiIntStatisticData.ol_overflows;
    pSystemMetrics->ITPOverflowCount = kmiIntStatisticData.isp_overflows;
    for (i = 0; i < KMI_LISTS; i++) {
        /* the two reads are list_start.row[i][0] and row[i][1] */
        pSystemMetrics->DMADataAddress[0][i] =
            (KMDWORD)kmiDeviceExtension.list_start.word[i * KMI_SLOTS];
        /* NOLINTBEGIN(readability-redundant-casting) */
        pSystemMetrics->DMADataAddress[1][i] =
            (KMDWORD)((PKMDWORD volatile *)&kmiDeviceExtension.list_start
                          .word[1])[i * KMI_SLOTS];
        /* NOLINTEND(readability-redundant-casting) */
        pSystemMetrics->InternalVertexBufSize[i] =
            kmiDeviceExtension.list_limit[i];
        pSystemMetrics->MaxVertexBufSize[i] = kmiIntStatisticData.list_max[i];
    }
    pSystemMetrics->LastTATime = kmiIntStatisticData.ta_time;
    pSystemMetrics->LastRenderTime = kmiIntStatisticData.render_time;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmfSetTimeOutCount(KMDWORD nVertexTimeOut, KMDWORD nRenderTimeOut)
{
    KMDWORD revision;

    kmiDeviceExtension.vertex_timeout = nVertexTimeOut;
    kmiDeviceExtension.render_timeout = nRenderTimeOut;
    if (nRenderTimeOut == 0) {
        kmiDeviceExtension.capabilities |= KMI_CAP_RESET_BEFORE_RENDER;
    } else {
        revision = BUS_REVISION;
        switch (revision) {
        case 4:
        case 5:
        case 6:
        case 8:
            kmiDeviceExtension.capabilities |= KMI_CAP_RESET_BEFORE_RENDER;
            break;
        case 0:
        case 1:
        case 2:
        case 9:
        default:
            kmiDeviceExtension.capabilities &= ~KMI_CAP_RESET_BEFORE_RENDER;
            break;
        }
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmfInitializeYUVConverter(PKMSURFACEDESC pSurface, KMDWORD TextureType,
                                   KMDWORD ConvertMode, KMDWORD xMBSize,
                                   KMDWORD yMBSize)
{
    KMDWORD form;
    KMDWORD control;

    form = 0;
    if (TextureType == KM_TEXTURE_YUV422) {
        form = YUV_422;
    }
    if (ConvertMode == KMF_YUVCONVERT_ONE_TEXTURE) {
        control = YUV_SIZE(xMBSize, yMBSize) | form;
    } else {
        control = YUV_SIZE(xMBSize, yMBSize) | form | YUV_TEXTURES;
    }
    kmiWriteRegister(TA_YUV_CONTROL, control);
    kmiWriteRegister(TA_YUV_BASE, (KMDWORD)pSurface->pSurface);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmfSetCommonModifier(PKMDWORD pCommonBuffer, KMDWORD BufferSize)
{
    if (BufferSize == 0) {
        kmiDeviceExtension.common_modifier = FALSE;
        return KMSTATUS_SUCCESS;
    } else {
        kmiDeviceExtension.common_modifier = TRUE;
    }
    if (((KMDWORD)pCommonBuffer & TRANSFER_MASK) != 0 ||
        (BufferSize & TRANSFER_MASK) != 0) {
        kmiDeviceExtension.common_modifier = FALSE;
        return KMSTATUS_INVALID_ADDRESS;
    }
    kmiDeviceExtension.common_modifier_data = pCommonBuffer;
    kmiDeviceExtension.common_modifier_size = BufferSize;
    return KMSTATUS_SUCCESS;
}

/* kmdevice_kamui_lib.c's wait for the next vertical blank, which no header
 * declares */
void kmiWaitVlank(void);
/* an export of Kamui's that no header declares */
KMSTATUS
kmfSetVirticalFilterMode(KMDWORD mode); /* NOLINT(misc-use-internal-linkage) */

/* set the display's vertical factor, field starts and lines read for mode, a
 * FILTER_ value. any other mode acts as FILTER_KEEP. after a vertical blank,
 * the call turns the display's frame buffer reads off and blanks the picture.
 * it then writes VIDEO_START_Y, FB_READ_SIZE and SCALER_CONTROL.
 * kmiDeviceExtension's values for them stay as the display mode set them.
 * setting display_changed has the interrupt handler write video_control and
 * fb_read_control back at the next frame it shows. kmfSetVirticalFilterMode
 * returns KMSTATUS_SUCCESS */
KMSTATUS kmfSetVirticalFilterMode(KMDWORD mode)
{
    KMDWORD scaler;
    KMDWORD size;
    KMDWORD lines;
    KMDWORD first_field;
    KMDWORD second_field;
    KMDWORD factor;
    KMDWORD control;
    KMDWORD start;

    first_field = kmiDeviceExtension.origin_y1;
    second_field = kmiDeviceExtension.origin_y2;
    lines = kmiDeviceExtension.fb_lines;
    size = kmiDeviceExtension.fb_read_size & ~(READ_LINES << READ_LINES_SHIFT);
    scaler = kmiDeviceExtension.scaler_control;
    factor = scaler & VERTICAL_SCALE;
    switch (mode) {
    case FILTER_TRUNCATE:
        factor = factor & TRUNCATED_FACTOR;
        break;
    case FILTER_KEEP:
        break;
    default:
        break;
    case FILTER_NTSC:
        if ((kmiDeviceExtension.display_mode & VIDEO_OUTPUT) == KM_NTSC) {
            if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
                if (FLICKER_FREE) {
                    break;
                }
                factor = NTSC_FILTER_SCALE;
                first_field = first_field + NTSC_FILTER_START;
                lines = NTSC_FILTER_LINES;
                second_field = second_field + NTSC_FILTER_START;
            }
        }
        break;
    }
    control = (scaler & ~VERTICAL_SCALE) | factor;
    start =
        (first_field + kmiDeviceExtension.offset_y) |
        ((second_field + kmiDeviceExtension.offset_y) << SECOND_FIELD_SHIFT);
    size |= (lines & READ_LINES) << READ_LINES_SHIFT;
    kmiWaitVlank();
    kmiWriteRegister(FB_READ_CONTROL,
                     kmiDeviceExtension.fb_read_control & ~FB_READ_ENABLE);
    kmiWriteRegister(VIDEO_CONTROL,
                     kmiDeviceExtension.video_control | VIDEO_BLANK);
    kmiWriteRegister(VIDEO_START_Y, start);
    kmiWriteRegister(FB_READ_SIZE, size);
    kmiWriteRegister(SCALER_CONTROL, control);
    kmiDeviceExtension.display_changed = TRUE;
    return KMSTATUS_SUCCESS;
}
