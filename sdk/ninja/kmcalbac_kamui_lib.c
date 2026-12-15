/* Kamui's interrupt callbacks, their defaults, and the scan line calls:
 * kmSetHSyncLine and kmGetCurrentScanline */
#include <kamui.h>
#include <machine.h>

/* the video chip's registers, as offsets into its register block */
#define HBLANK_INTERRUPT 0x0c8
#define SYNC_STATUS 0x10c

/* the current scan line, in SYNC_STATUS */
#define SCAN_LINE 0x3ff

/* HBLANK_INTERRUPT's fields: the line that raises the interrupt, and above it
 * the start of the horizontal blank */
#define HBLANK_LINE 0x3ff
#define HBLANK_START 0x03ff0000

/* sync_load's high half counts a frame's scan lines. one bit further, the
 * shift halves the count: a field's lines, when the picture goes as two
 * fields */
#define SYNC_LINES_SHIFT 16
#define FIELD_LINES_SHIFT 17

static void callback_end_render(void *argument);
static void callback_vsync(void *argument);
static void callback_hsync(void *argument);
static void callback_texture_overflow(void *argument);
static void callback_strip_overrun(void *argument);
static void callback_end_vertex(void *argument);
static void callback_end_yuv(void *argument);
static void callback_wait_vsync(void *argument);
static void callback_fatal_error(void *error);

#ifdef KAMUI_111
static void callback_pal_ext(void *argument);
#endif

void kmiInitCallback(void)
{
    kmiDeviceExtension.unk_2a4 = 0;
    kmiDeviceExtension.callback[END_RENDER_CALLBACK].function =
        callback_end_render;
    kmiDeviceExtension.callback[END_RENDER_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[VSYNC_CALLBACK].function = callback_vsync;
    kmiDeviceExtension.callback[VSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[HSYNC_CALLBACK].function = callback_hsync;
    kmiDeviceExtension.callback[HSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[TEXTURE_OVERFLOW_CALLBACK].function =
        callback_texture_overflow;
    kmiDeviceExtension.callback[TEXTURE_OVERFLOW_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[STRIP_OVERRUN_CALLBACK].function =
        callback_strip_overrun;
    kmiDeviceExtension.callback[STRIP_OVERRUN_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[END_VERTEX_CALLBACK].function =
        callback_end_vertex;
    kmiDeviceExtension.callback[END_VERTEX_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[END_YUV_CALLBACK].function = callback_end_yuv;
    kmiDeviceExtension.callback[END_YUV_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].function =
        callback_wait_vsync;
    kmiDeviceExtension.callback[WAIT_VSYNC_CALLBACK].argument = 0;
    kmiDeviceExtension.callback[FATAL_ERROR_CALLBACK].function =
        callback_fatal_error;
    kmiDeviceExtension.callback[FATAL_ERROR_CALLBACK].argument = 0;
#ifdef KAMUI_111
    kmiDeviceExtension.callback[PAL_EXT_CALLBACK].function = callback_pal_ext;
    kmiDeviceExtension.callback[PAL_EXT_CALLBACK].argument = 0;
#endif
}

/* under KAMUI_111, PAL_EXT_CALLBACK has no case here. a null callback then
 * leaves that slot's function as it was, not callback_pal_ext */
static void reset_callback(volatile struct kmi_device_extension *device,
                           int slot)
{
    switch (slot) {
    case END_RENDER_CALLBACK:
        device->callback[END_RENDER_CALLBACK].function = callback_end_render;
        break;
    case VSYNC_CALLBACK:
        device->callback[VSYNC_CALLBACK].function = callback_vsync;
        break;
    case HSYNC_CALLBACK:
        device->callback[HSYNC_CALLBACK].function = callback_hsync;
        break;
    case TEXTURE_OVERFLOW_CALLBACK:
        device->callback[TEXTURE_OVERFLOW_CALLBACK].function =
            callback_texture_overflow;
        break;
    case STRIP_OVERRUN_CALLBACK:
        device->callback[STRIP_OVERRUN_CALLBACK].function =
            callback_strip_overrun;
        break;
    case END_VERTEX_CALLBACK:
        device->callback[END_VERTEX_CALLBACK].function = callback_end_vertex;
        break;
    case END_YUV_CALLBACK:
        device->callback[END_YUV_CALLBACK].function = callback_end_yuv;
        break;
    case WAIT_VSYNC_CALLBACK:
        device->callback[WAIT_VSYNC_CALLBACK].function = callback_wait_vsync;
        break;
    case FATAL_ERROR_CALLBACK:
        device->callback[FATAL_ERROR_CALLBACK].function = callback_fatal_error;
        break;
    }
}

void kmiRegisterCallback(volatile struct kmi_device_extension *device,
                         KMINT32 slot, PKMCALLBACKFUNC callback, void *argument)
{
    int mask = _builtin_get_imask();
    _builtin_set_imask(IMASK_ALL);
    if (callback) {
        ((struct kmi_device_extension *)device)->callback[slot].function =
            callback;
        device->callback[slot].argument = argument;
    } else {
        reset_callback(device, slot);
    }
    _builtin_set_imask(mask);
}

KMSTATUS kmSetEORCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_RENDER_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetVSyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiEnableVSyncInterrupt(1);
    kmiRegisterCallback(kmiHardwareResource, VSYNC_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetHSyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiEnableHSyncInterrupt(callback != 0);
    kmiRegisterCallback(kmiHardwareResource, HSYNC_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetHSyncLine(KMINT32 line)
{
    KMINT32 origin;
    KMINT32 lines;
    KMINT32 position;
    KMINT32 low;
    KMINT32 value;

    origin = kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y;
    if (TWO_FIELDS) {
        lines = kmiDeviceExtension.sync_load >> FIELD_LINES_SHIFT;
    } else {
        lines = kmiDeviceExtension.sync_load >> SYNC_LINES_SHIFT;
    }
    if (VGA_MODE) {
        position = line + origin;
    } else if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
        position = (line / 2) + origin;
    } else {
        position = line + origin;
    }
    if (position < 0) {
        position += lines;
    }
    if (position > lines) {
        position = lines;
    }
    if (position < 0) {
        position = 0;
    }
    low = position & HBLANK_LINE;
    value = kmiDeviceExtension.hblank_interrupt & HBLANK_START;
    value |= low;
    kmiDeviceExtension.hblank_interrupt = value;
    kmiWriteRegister(HBLANK_INTERRUPT, value);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmGetCurrentScanline(KMINT32 *line)
{
    register KMDWORD status;
    KMINT32 position;
    KMINT32 origin;
    KMINT32 visible;
    KMINT32 lines;
    KMFLOAT scale;

    if (kmiDeviceExtension.capabilities & KMI_CAP_SYNC_STATUS) {
        status = kmiReadRegister(SYNC_STATUS);
        position = status & SCAN_LINE;
    } else {
        position = 0;
#ifdef NONMATCHING
        /* a chip without KMI_CAP_SYNC_STATUS has no status to read. a status
         * of 0 has the two-field test below leave position as it is */
        status = 0;
#endif
    }
    scale = 1.0F;
    origin = kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y;
    if (VGA_MODE) {
        visible = 480;
    } else if (TWO_FIELDS) {
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            visible = 480;
            scale = 1.0F;
            origin += origin;
        } else {
            visible = 240;
            origin += origin;
            scale = 0.5F;
        }
    } else {
        visible = 240;
    }
    lines = kmiDeviceExtension.sync_load >> SYNC_LINES_SHIFT;
    if (TWO_FIELDS) {
        /* @bug on a chip without KMI_CAP_SYNC_STATUS, the test reads a
         * status nothing has set */
        if (status & 0x40000) {
            position++;
        }
    }
    position -= origin;
    position *= scale;
    if (position <= visible) {
        *line = position;
    } else {
        *line = position - lines;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetTexOverflowCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, TEXTURE_OVERFLOW_CALLBACK,
                        callback, argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetStripOverRunCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, STRIP_OVERRUN_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetEndOfVertexCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_VERTEX_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetEndOfYUVCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, END_YUV_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetWaitVsyncCallback(PKMCALLBACKFUNC callback, void *argument)
{
    kmiRegisterCallback(kmiHardwareResource, WAIT_VSYNC_CALLBACK, callback,
                        argument);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmfSetFatalErrorCallback(PKMCALLBACKFUNC callback)
{
    kmiRegisterCallback(kmiHardwareResource, FATAL_ERROR_CALLBACK, callback, 0);
    return KMSTATUS_SUCCESS;
}

#ifdef KAMUI_111
/* register callback for PAL_EXT_CALLBACK. kmSetDisplayMode calls it with a
 * PalExtInfo for an extended-height PAL mode, and the callback sets the
 * record's pal_ext_mode. a null callback leaves the last one registered.
 * kmSetPALEXTCallback returns KMSTATUS_SUCCESS. no header declares the call, so
 * njSystem.c declares it itself */
KMSTATUS kmSetPALEXTCallback(PKMCALLBACKFUNC callback)
{
    kmiRegisterCallback(kmiHardwareResource, PAL_EXT_CALLBACK, callback, 0);
    return KMSTATUS_SUCCESS;
}
#endif

static void callback_end_render(void *argument)
{
}

static void callback_vsync(void *argument)
{
}

static void callback_hsync(void *argument)
{
}

static void callback_texture_overflow(void *argument)
{
}

static void callback_strip_overrun(void *argument)
{
}

static void callback_end_vertex(void *argument)
{
}

static void callback_end_yuv(void *argument)
{
}

static void callback_wait_vsync(void *argument)
{
}

static void callback_fatal_error(void *error)
{
    KMPACKEDARGB color;

    /* @bug a code other than the four KMI_FATAL_ codes sets the border to a
     * color nothing has set */
    switch ((KMDWORD)error) {
    case KMI_FATAL_DMA_QUEUE_FULL:
        color.dwPacked = 0xff0000ff;
        break;
    case KMI_FATAL_LIST_LIMIT:
        color.dwPacked = 0xffff0000;
        break;
    case KMI_FATAL_NO_ROOM:
        color.dwPacked = 0xff00ff00;
        break;
    case KMI_FATAL_FLIP_TIMEOUT:
        color.dwPacked = 0xffff00ff;
        break;
    }
    kmSetBorderColor(color);
    for (;;) {
    }
}

#ifdef KAMUI_111
/* what kmSetDisplayMode passes the PAL_EXT_CALLBACK callback, as
 * kmdevice_kamui_lib.c defines it too */
typedef struct {
    KMINT32 display_mode;
    KMINT32 pal_ext_mode;
} PalExtInfo;

/* the default PAL_EXT_CALLBACK callback: every extended-height PAL mode takes
 * pal_heights[1] */
static void callback_pal_ext(void *argument)
{
    ((PalExtInfo *)argument)->pal_ext_mode = 1;
}
#endif
