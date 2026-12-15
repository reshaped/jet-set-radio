/* Kamui's frame buffer surfaces and display size */
#include <kamui.h>
#include <sg_xpt.h>

/* fb_read_control's strip fields. bit STRIP_ON_SHIFT turns the strip buffer
 * on. STRIP_HEIGHT, from bit STRIP_HEIGHT_SHIFT, holds a strip's height in
 * units of 1 << STRIP_UNIT_SHIFT lines. STRIP_KEEP masks both fields off.
 * STRIP_ROUND rounds a height up to a whole unit */
#define STRIP_ON_SHIFT 22
#define STRIP_HEIGHT 0x1f
#define STRIP_HEIGHT_SHIFT 16
#define STRIP_UNIT_SHIFT 5
#define STRIP_KEEP 0xffa0ffff
#define STRIP_ROUND 31

#ifdef KAMUI_111
/* PAL_EXT is a mode that takes its height from pal_heights. a mode whose
 * PAL_EXT_480 bits are PAL_EXT's alone is a 240-line PAL_EXT mode, which takes
 * half the height */
#define PAL_EXT (KM_PAL | KM_DSPMODE_HEIGHT_EXT)
#define PAL_EXT_480 (PAL_EXT | KM_DSPMODE_HEIGHT_480)
#endif

/* the kmiSystemConfig request kmCreateFrameBufferSurface fills next, 0 or 1 */
static KMINT32 next_request = 0;

KMSTATUS kmCreateFrameBufferSurface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                    KMINT32 nHeight, KMBOOLEAN fStripBuffer,
                                    KMBOOLEAN fBufferClear)
{
    KMDWORD zero[640];
    KMDWORD bit_depth[6] = {KMI_BITDEPTH_16, KMI_BITDEPTH_16, KMI_BITDEPTH_16,
                            KMI_BITDEPTH_16, KMI_BITDEPTH_24, KMI_BITDEPTH_32};
    KMSTATUS status;
    KMDWORD i;

    kmiSystemConfig.request[next_request].surface = pSurfaceDesc;
    kmiSystemConfig.request[next_request].width = nWidth;
    kmiSystemConfig.request[next_request].height = nHeight;
    kmiSystemConfig.strip_buffer = fStripBuffer;
    kmiSystemConfig.request[next_request].clear = fBufferClear;
    next_request = (next_request + 1) & 1;
    kmiDeviceExtension.strip_buffer = fStripBuffer;
    if (kmiSystemConfig.buffer_mode) {
        kmiGetDisplayData(DISPLAY_BPP, fStripBuffer, nHeight);
    }
    if (kmiGetSysConfigFlag() == KMI_CONFIGURED) {
        status = kmiFBalloc(kmiSystemConfig.frame_buffer_size, pSurfaceDesc);
        if (status) {
            return status;
        }
        pSurfaceDesc->SurfaceType = KM_SURFACETYPE_FRAMEBUFFER;
        pSurfaceDesc->BitDepth = bit_depth[kmiDeviceExtension.bpp];
        pSurfaceDesc->PixelFormat = kmiDeviceExtension.bpp;
        pSurfaceDesc->u0.Width = kmiSystemConfig.width;
        pSurfaceDesc->u1.Height = kmiSystemConfig.height;
        if (fStripBuffer == TRUE) {
            pSurfaceDesc->fSurfaceFlags = 1;
        } else {
            pSurfaceDesc->fSurfaceFlags = 0;
        }
        if (fBufferClear == TRUE) {
            for (i = 0; i < 640; i++) {
                zero[i] = 0;
            }
            for (i = 0; i < pSurfaceDesc->uSize.dwFrameBufferSize;
                 i += sizeof(zero)) {
                do {
                    kmiCopyToPVRMemory((char *)pSurfaceDesc->pSurface + i,
                                       &zero, sizeof(zero));
                } while (0);
            }
        }
    } else {
        kmiAddSysConfigFlag(KMI_CONFIG_FRAME_BUFFER);
    }
    return KMSTATUS_SUCCESS;
}

void kmiGetDisplayData(KMDWORD bpp, KMDWORD strip_buffer, KMDWORD height)
{
    KMDWORD pixel_bits[6] = {16, 16, 16, 16, 24, 32};
    KMINT32 width;

    if (kmiDeviceExtension.video_mode == KM_VGA ||
        (kmiDeviceExtension.display_mode & KM_DSPMODE_WIDTH_640)) {
        width = 640;
    } else {
        width = 320;
    }
    if (strip_buffer == TRUE) {
        height = (height + STRIP_ROUND) & ~STRIP_ROUND;
        kmiDeviceExtension.fb_read_control =
            (kmiDeviceExtension.fb_read_control & STRIP_KEEP) |
            (strip_buffer << STRIP_ON_SHIFT) |
            (((height >> STRIP_UNIT_SHIFT) & STRIP_HEIGHT)
             << STRIP_HEIGHT_SHIFT);
    } else if (kmiDeviceExtension.video_mode == KM_VGA) {
        height = 480;
    } else if (FLICKER_FREE) {
        height = 240;
    } else if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
#ifdef KAMUI_111
        if ((kmiDeviceExtension.display_mode & PAL_EXT) == PAL_EXT) {
            height =
                kmiDeviceExtension.pal_heights[kmiDeviceExtension.pal_ext_mode];
        } else {
            height = 480;
        }
    } else if ((kmiDeviceExtension.display_mode & PAL_EXT_480) == PAL_EXT) {
        height =
            kmiDeviceExtension.pal_heights[kmiDeviceExtension.pal_ext_mode] / 2;
#else
        height = 480;
#endif
    } else {
        height = 240;
    }
    kmiSystemConfig.width = width;
    kmiSystemConfig.height = height;
    if (bpp != DISPLAY_BPP) {
        kmiSystemConfig.bytes_per_pixel = pixel_bits[bpp] >> 3;
    } else {
        kmiSystemConfig.bytes_per_pixel =
            pixel_bits[kmiDeviceExtension.bpp] >> 3;
    }
    kmiSystemConfig.frame_buffer_size = kmiSystemConfig.width *
                                        kmiSystemConfig.height *
                                        kmiSystemConfig.bytes_per_pixel;
}
