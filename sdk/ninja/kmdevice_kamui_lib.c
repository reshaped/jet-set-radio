/* Kamui's display setup: the device, display mode, filters, blanking and
 * picture position */
#include <kamui.h>
#include <sg_xpt.h>

/* the video chip's registers, as offsets into its register block */
#define FB_READ_CONTROL 0x044
#define FB_WRITE_CONTROL 0x048
#define FB_WRITE_STRIDE 0x04c
#define FB_READ_SIZE 0x05c
#define FB_CLIP_X 0x068
#define FB_CLIP_Y 0x06c
#define VIDEO_CONTROL 0x0e8
#define VIDEO_START_X 0x0ec
#define VIDEO_START_Y 0x0f0
#define SCALER_CONTROL 0x0f4
#define Y_COEFFICIENTS 0x118

#define FB_READ_ON 1 /* FB_READ_CONTROL: the display reads the frame buffer */
#define VIDEO_BLANK 8 /* VIDEO_CONTROL: the picture is blanked */

/* a move across must leave origin_x + nXAdjust above START_X_FLOOR */
#define START_X_FLOOR 10

#ifdef KAMUI_111
/* an extended-height PAL display mode, and its height. pal_ext_mode, which the
 * PAL_EXT_CALLBACK callback sets, picks the height in pal_heights. a 240-line
 * mode takes half of it */
#define PAL_EXT (KM_PAL | KM_DSPMODE_HEIGHT_EXT)
#define PAL_EXT_HEIGHT                                                         \
    kmiDeviceExtension.pal_heights[kmiDeviceExtension.pal_ext_mode]

/* what kmSetDisplayMode passes the PAL_EXT_CALLBACK callback: the display
 * mode, and the pal_ext_mode the callback sets */
typedef struct {
    KMINT32 display_mode;
    KMINT32 pal_ext_mode;
} PalExtInfo;
#endif

/* the display mode bits that send the picture as two fields, on any video
 * output but VGA */
#define TWO_FIELD_MODES                                                        \
    (KM_DSPMODE_INTERLACE | KM_DSPMODE_PSEUDONONINTERLACE |                    \
     KM_DSPMODE_HEIGHT_480)

/* write the display registers from Kamui's copies, with frame buffer reads off
 * and the picture blanked */
static void write_display_registers(void)
{
    kmiWriteRegister(FB_CLIP_X, kmiDeviceExtension.fb_clip_x);
    kmiWriteRegister(FB_CLIP_Y, kmiDeviceExtension.fb_clip_y);
    kmiWriteRegister(FB_READ_SIZE, kmiDeviceExtension.fb_read_size);
    kmiWriteRegister(FB_WRITE_STRIDE, kmiDeviceExtension.fb_write_stride);
    kmiWriteRegister(Y_COEFFICIENTS, kmiDeviceExtension.y_coefficients);
    kmiWriteRegister(SCALER_CONTROL, kmiDeviceExtension.scaler_control);
    kmiWriteRegister(FB_WRITE_CONTROL, kmiDeviceExtension.fb_write_control);
    kmiWriteRegister(FB_READ_CONTROL,
                     kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
    kmiWriteRegister(VIDEO_CONTROL,
                     kmiDeviceExtension.video_control | VIDEO_BLANK);
}

void kmiWaitVlank(void)
{
    KMDWORD count;

    count = kmiDeviceExtension.vsync_count;
    while (count == kmiDeviceExtension.vsync_count) {
    }
}

KMSTATUS kmInitDevice(KMVIDEOMODE nVideoMode)
{
    kmiInitializeDriver();
    if (nVideoMode > KM_PAL || nVideoMode < KM_NTSC) {
        return KMSTATUS_INVALID_VIDEO_MODE;
    }
    kmiDeviceExtension.video_mode =
        kmiGetProfileInt("KAMUI", "VideoMode", nVideoMode & VIDEO_OUTPUT);
    kmiInitializeHardware();
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetDisplayMode(KMDISPLAYMODE nDisplayMode, KMBPPMODE nBpp,
                          KMBOOLEAN fDither, KMBOOLEAN fAntiAlias)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMBOOLEAN anti_alias;
    KMBOOLEAN dither;
    KMBOOLEAN interlace;
    KMDWORD width;
    KMDWORD height;
#ifdef KAMUI_111
    PalExtInfo pal;
#endif

    kmiDiscardRenderPipeline();
    nDisplayMode = kmiGetProfileInt("KAMUI", "DisplayMode", nDisplayMode);
    fAntiAlias = kmiGetProfileInt("KAMUI", "AntiAlias", fAntiAlias);
    fDither = kmiGetProfileInt("KAMUI", "Dither", fDither);
    kmiDeviceExtension.video_mode = nDisplayMode & VIDEO_OUTPUT;
#ifdef KAMUI_111
    if ((nDisplayMode & PAL_EXT) == PAL_EXT) {
        pal.display_mode = nDisplayMode;
        kmiDeviceExtension.callback[PAL_EXT_CALLBACK].function(&pal);
        kmiDeviceExtension.pal_ext_mode = pal.pal_ext_mode;
        /* a pal_ext_mode outside pal_heights becomes 1, the default
         * callback's */
        if (kmiDeviceExtension.pal_ext_mode < 0 ||
            kmiDeviceExtension.pal_ext_mode > 4) {
            kmiDeviceExtension.pal_ext_mode = 1;
        }
    }
#endif
    switch (nBpp) {
    case KM_DSPBPP_ARGB8888:
    case KM_DSPBPP_RGB888:
    case KM_DSPBPP_ARGB1555:
    case KM_DSPBPP_RGB555:
    case KM_DSPBPP_RGB565:
        break;
    default:
        status = KMSTATUS_INVALID_DISPLAY_MODE;
        break;
    }
    if (fAntiAlias) {
        anti_alias = TRUE;
    } else {
        anti_alias = FALSE;
    }
    if (fDither) {
        dither = TRUE;
    } else {
        dither = FALSE;
    }
    if (status == KMSTATUS_SUCCESS) {
        kmiDeviceExtension.display_mode = nDisplayMode;
        kmiDeviceExtension.bpp = nBpp;
        kmiDeviceExtension.dither = dither;
        kmiDeviceExtension.anti_alias = anti_alias;
        if (kmiDeviceExtension.display_mode == KM_DSPMODE_VGA) {
            width = 640;
            height = 480;
            interlace = FALSE;
            kmiDeviceExtension.picture_lines = height;
        } else {
            if ((kmiDeviceExtension.display_mode & KM_VGA) != KM_VGA &&
                (kmiDeviceExtension.display_mode & TWO_FIELD_MODES) && 1) {
                interlace = TRUE;
            } else {
                interlace = FALSE;
            }
            if (kmiDeviceExtension.display_mode & KM_DSPMODE_WIDTH_640) {
                width = 640;
            } else {
                width = 320;
            }
            if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
#ifdef KAMUI_111
                if ((kmiDeviceExtension.display_mode & PAL_EXT) == PAL_EXT) {
                    height = PAL_EXT_HEIGHT;
                } else {
                    height = 480;
                }
                kmiDeviceExtension.picture_lines = (KMINT32)height / 2;
            } else {
                if ((kmiDeviceExtension.display_mode & PAL_EXT) == PAL_EXT) {
                    height = PAL_EXT_HEIGHT / 2;
                } else {
                    height = 240;
                }
                kmiDeviceExtension.picture_lines = height;
            }
#else
                height = 480;
            } else {
                height = 240;
            }
            kmiDeviceExtension.picture_lines = 240;
#endif
        }
        switch (kmiDeviceExtension.video_mode) {
        case KM_VGA:
            status = KMSTATUS_SUCCESS;
            kmiInitVGA();
            break;
        case KM_NTSC:
            status = KMSTATUS_SUCCESS;
            kmiInitNTSC();
            break;
        case KM_PAL:
            status = KMSTATUS_SUCCESS;
            kmiInitPAL();
            break;
        default:
            status = KMSTATUS_INVALID_DISPLAY_MODE;
            break;
        }
        kmiFBControl(width, height, nBpp, interlace, dither, anti_alias);
        write_display_registers();
    }
    return status;
}

KMSTATUS kmBlankScreen(KMBOOLEAN bBlanking)
{
    if (bBlanking == TRUE) {
        kmiWriteRegister(FB_READ_CONTROL,
                         kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
        kmiWriteRegister(VIDEO_CONTROL,
                         kmiDeviceExtension.video_control | VIDEO_BLANK);
    } else {
        kmiWriteRegister(FB_READ_CONTROL,
                         kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
        kmiWriteRegister(VIDEO_CONTROL, kmiDeviceExtension.video_control);
    }
    kmiWriteRegister(FB_READ_CONTROL, kmiDeviceExtension.fb_read_control);
    return KMSTATUS_SUCCESS;
}

/* set the display mode's frame buffer up again, dithered and anti-aliased as
 * fDither and fAntiAlias say. the registers change after the next vertical
 * blank, and the picture is left shown. the tile accelerator and the renderer
 * are reset, and the tile accelerator's banks laid out again. after another
 * blank, kmChangeDisplayFilterMode returns KMSTATUS_SUCCESS */
KMSTATUS kmChangeDisplayFilterMode(KMBOOLEAN fDither, KMBOOLEAN fAntiAlias)
{
    KMDWORD depth[6] = {16, 16, 16, 16, 24, 32};
    KMBOOLEAN anti_alias;
    KMBOOLEAN dither;
    KMBOOLEAN interlace;
    KMINT32 width;
    KMINT32 height;

    kmiDiscardRenderPipeline();
    if (fAntiAlias) {
        anti_alias = TRUE;
    } else {
        anti_alias = FALSE;
    }
    if (fDither) {
        dither = TRUE;
    } else {
        dither = FALSE;
    }
    kmiDeviceExtension.dither = dither;
    kmiDeviceExtension.anti_alias = anti_alias;
    if (kmiDeviceExtension.display_mode == KM_DSPMODE_VGA) {
        width = 640;
        height = 480;
        interlace = FALSE;
    } else {
        if ((kmiDeviceExtension.display_mode & KM_VGA) != KM_VGA &&
            (kmiDeviceExtension.display_mode & TWO_FIELD_MODES) && 1) {
            interlace = TRUE;
        } else {
            interlace = FALSE;
        }
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_WIDTH_640) {
            width = 640;
        } else {
            width = 320;
        }
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            height = 480;
        } else {
            height = 240;
        }
    }
    kmiWaitVlank();
    kmiFBControl(width, height, kmiDeviceExtension.bpp, interlace, dither,
                 anti_alias);
    write_display_registers();
    kmiWriteRegister(FB_READ_CONTROL,
                     kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
    kmiWriteRegister(VIDEO_CONTROL, kmiDeviceExtension.video_control);
    kmiWriteRegister(FB_READ_CONTROL, kmiDeviceExtension.fb_read_control);
    kmiResetBoard();
    kmiSetTAEnvironment(
        kmiDeviceExtension.ta_layout[0].region_array >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].object_list >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].isp_params >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].tsp_params >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_options, 0);
    kmiDeviceExtension.display_changed = TRUE;
    kmiWaitVlank();
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmStopDisplayFrameBuffer(void)
{
    kmiWriteRegister(FB_READ_CONTROL,
                     kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
    kmiWriteRegister(VIDEO_CONTROL,
                     kmiDeviceExtension.video_control | VIDEO_BLANK);
    kmiDiscardRenderPipeline();
    kmiResetBoard();
    kmiWriteRegister(FB_READ_CONTROL,
                     kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
    kmiWriteRegister(VIDEO_CONTROL,
                     kmiDeviceExtension.video_control | VIDEO_BLANK);
    kmiWaitVlank();
    kmiDeviceExtension.display_changed = TRUE;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmAdjustDisplayCenter(long nXAdjust, long nYAdjust)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMDWORD size;
    KMDWORD lines;

    if (kmiDeviceExtension.origin_x + nXAdjust > START_X_FLOOR) {
        if (kmiDeviceExtension.offset_x != nXAdjust) {
            kmiDeviceExtension.offset_x = nXAdjust;
            kmiDeviceExtension.video_start_x =
                kmiDeviceExtension.origin_x + kmiDeviceExtension.offset_x;
            kmiWriteRegister(VIDEO_START_X, kmiDeviceExtension.video_start_x);
        }
    } else {
#ifdef KAMUI_111
        status = KMSTATUS_OUT_OF_RANGE;
#else
        status = KMSTATUS_SUCCESS;
#endif
    }
    if (kmiDeviceExtension.origin_y1 + nYAdjust > 0 ||
        kmiDeviceExtension.origin_y2 + nYAdjust > 0) {
        if (kmiDeviceExtension.offset_y != nYAdjust) {
#ifdef KAMUI_111
            /* KAMUI_111 rewrites the read size at every move. a move to 0
             * or up gives its line field the mode's line count less 2 */
            kmiDeviceExtension.video_start_y =
                ((KMINT32)nYAdjust + kmiDeviceExtension.origin_y1) |
                (((KMINT32)nYAdjust + kmiDeviceExtension.origin_y2)
                 << SECOND_FIELD_SHIFT);
            kmiWriteRegister(VIDEO_START_Y, kmiDeviceExtension.video_start_y);
            size = kmiDeviceExtension.fb_read_size &
                   ~(READ_LINES << READ_LINES_SHIFT);
            if (nYAdjust > 0) {
                lines = kmiDeviceExtension.fb_lines;
                if (kmiDeviceExtension.skip_lines < nYAdjust) {
                    lines -= nYAdjust;
                } else {
                    lines -= kmiDeviceExtension.skip_lines;
                }
                if (nYAdjust + lines > kmiDeviceExtension.fb_lines) {
                    lines = kmiDeviceExtension.fb_lines -
                            kmiDeviceExtension.skip_lines;
                }
                if (kmiDeviceExtension.fb_lines < lines) {
                    kmiDeviceExtension.fb_lines = lines;
                }
            } else if (VGA_MODE) {
                lines = 480 - 2;
            } else if ((kmiDeviceExtension.display_mode & PAL_EXT) == PAL_EXT) {
                lines = PAL_EXT_HEIGHT / 2 - 2;
            } else {
                lines = 240 - 2;
            }
            kmiDeviceExtension.offset_y = nYAdjust;
            kmiDeviceExtension.fb_read_size =
                ((lines & READ_LINES) << READ_LINES_SHIFT) | size;
            kmiWriteRegister(FB_READ_CONTROL,
                             kmiDeviceExtension.fb_read_control & ~FB_READ_ON);
            kmiWriteRegister(FB_READ_SIZE, kmiDeviceExtension.fb_read_size);
            kmiWriteRegister(FB_READ_CONTROL,
                             kmiDeviceExtension.fb_read_control);
        }
    } else {
        status = KMSTATUS_OUT_OF_RANGE;
#else
            kmiDeviceExtension.offset_y = nYAdjust;
            kmiDeviceExtension.video_start_y =
                (kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y) |
                ((kmiDeviceExtension.origin_y2 + kmiDeviceExtension.offset_y)
                 << SECOND_FIELD_SHIFT);
            kmiWriteRegister(VIDEO_START_Y, kmiDeviceExtension.video_start_y);
            /* @bug only a move down rewrites the read size. a move to 0 or up
             * keeps the read size an earlier move down shrank */
            if (nYAdjust > 0) {
                size = kmiDeviceExtension.fb_read_size &
                       ~(READ_LINES << READ_LINES_SHIFT);
                lines = kmiDeviceExtension.fb_lines;
                if (kmiDeviceExtension.skip_lines <
                    kmiDeviceExtension.offset_y) {
                    lines -= kmiDeviceExtension.offset_y;
                } else {
                    lines -= kmiDeviceExtension.skip_lines;
                }
                if (kmiDeviceExtension.offset_y + lines >
                    kmiDeviceExtension.fb_lines) {
                    lines = kmiDeviceExtension.fb_lines -
                            kmiDeviceExtension.skip_lines;
                }
                if (kmiDeviceExtension.fb_lines < lines) {
                    kmiDeviceExtension.fb_lines = lines;
                }
                kmiDeviceExtension.fb_read_size =
                    ((lines & READ_LINES) << READ_LINES_SHIFT) | size;
                /* frame buffer reads are stopped while the read size changes */
                kmiWriteRegister(FB_READ_CONTROL,
                                 kmiDeviceExtension.fb_read_control &
                                     ~FB_READ_ON);
                kmiWriteRegister(FB_READ_SIZE, kmiDeviceExtension.fb_read_size);
                kmiWriteRegister(FB_READ_CONTROL,
                                 kmiDeviceExtension.fb_read_control);
            }
        }
    } else {
        status = KMSTATUS_SUCCESS;
#endif
    }
    return status;
}
