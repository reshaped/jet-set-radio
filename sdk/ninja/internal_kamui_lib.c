/* Kamui's driver state, and the hardware's setup and release */
#include <kamui.h>
#include <string.h>

/* the 4 MB step from one bank to the other. bank 1's ta_layout lies BANK_STEP
 * above bank 0's, and bank 1's bank_limit BANK_STEP below bank 0's */
#define BANK_STEP 0x400000
/* bank 0's bank_limit. nothing reads either bank's */
#define BANK0_LIMIT 0x7d0000
/* the tile accelerator's area sizes round down to a multiple of
 * 1 << AREA_UNIT_SHIFT bytes. that is 2 KB */
#define AREA_UNIT_SHIFT 11
/* kmiWaitAccurate's loop passes for each second it waits */
#define PASSES_PER_SECOND 2000.0F

static char driver_notice[621] =
    "\r\n"
    "COPYRIGHT        (C) NEC        Corporation 1998\r\n"
    "\r\n"
    "All rights reserved by NEC Corporation. This program must be\r\n"
    "used solely for the purpose for which it was furnished by NEC\r\n"
    "Corporation. No part of this program may be reproduced or\r\n"
    "disclosed to others, in any form, without the prior written\r\n"
    "permission of NEC Corporation.\r\n"
    "Use of copyright notice does not evidence publication of this\r\n"
    "program.\r\n"
    "\r\n"
    "Developed by \r\n"
    " * Semiconductor Solution Engineering Division\r\n"
    "   NEC Corpolation.\r\n"
    " * Home Multimedia Development Division\r\n"
    "   NEC Corpolation\r\n"
    " * Client Server Software Development Division\r\n"
    "   NEC Software,Ltd.\r\n";

const char *const kmiBtBuild =
#ifdef KAMUI_111
    "\nKAMUI Ver 1.11.0.0 Build:Jul 26 1999 19:23:10\n";
#else
    "\nKAMUI Ver 1.09 Build:Jun 08 1999 17:54:25\n";
#endif

/* the pointer itself is volatile: kmiInitializeDriver loads it back after
 * storing it, and clears the record through it */
volatile struct kmi_device_extension *volatile kmiHardwareResource = 0;
volatile struct kmi_device_extension kmiDeviceExtension;
struct kmi_version_info kmiVersionInfo;

KMSTATUS kmiInitTimer(void)
{
    return KMSTATUS_SUCCESS;
}

void kmiInitializeDriver(void)
{
    KMDWORD object_offset;
    KMDWORD isp_offset;
    KMDWORD tsp_offset;
    KMDWORD region_size;
    KMDWORD object_size;
    KMDWORD isp_size;
    KMDWORD tsp_size;
    int i;

    if (!kmiHardwareResource) {
        kmiHardwareResource = &kmiDeviceExtension;
        memset((void *)kmiHardwareResource, 0, sizeof(kmiDeviceExtension));
    } else {
    }
    kmiVersionInfo.major = 3;
    kmiVersionInfo.minor = 2;
    kmiVersionInfo.revision = 6;
    kmiVersionInfo.build = 0;
    kmiVersionInfo.copyright = driver_notice;
    kmiDeviceExtension.version = &kmiVersionInfo;
    kmiDeviceExtension.strip_buffer = 0;
    kmiDeviceExtension.level_adjust = 0;
    kmiDeviceExtension.skip_lines = 0;
    kmiDeviceExtension.offset_x = 0;
    kmiDeviceExtension.offset_y = 0;
#ifdef KAMUI_111
    kmiDeviceExtension.pal_heights[0] = 496;
    kmiDeviceExtension.pal_heights[1] = 512;
    kmiDeviceExtension.pal_heights[2] = 528;
    kmiDeviceExtension.pal_heights[3] = 544;
    kmiDeviceExtension.pal_heights[4] = 560;
#endif
    kmiInitCallback();
    kmiDeviceExtension.render_busy = 0;
    kmiDeviceExtension.ta_busy = 0;
    kmiDeviceExtension.vsync_wait =
        kmiGetProfileInt("RENDER", "VSYNCCount", 1) - 1;
    kmiDeviceExtension.vsync_remaining = kmiDeviceExtension.vsync_wait;
    kmiDeviceExtension.memory_alignment = 0x10000;
    kmiDeviceExtension.texture_memory_size = 0x800000;
    kmiDeviceExtension.unk_01c = 0x800000;
    kmiDeviceExtension.global_clip = 0;
    kmiDeviceExtension.presort = 0;
    kmiDeviceExtension.regions_stale = 0;
    kmiDeviceExtension.strip_length = 3;
    kmiDeviceExtension.display_changed = 1;
    kmiInitializeBackGroundPlane();

    region_size = kmiGetProfileInt("RENDER", "RegionSize", 0x6000);
    object_size = kmiGetProfileInt("RENDER", "ObjListSize", 0x7a000);
    isp_size = kmiGetProfileInt("RENDER", "ISPParamSize", 0x180000);
    tsp_size = kmiGetProfileInt("RENDER", "TSPParamSize", 0x180000);
    region_size = (region_size >> AREA_UNIT_SHIFT) << AREA_UNIT_SHIFT;
    object_size = (object_size >> AREA_UNIT_SHIFT) << AREA_UNIT_SHIFT;
    isp_size = (isp_size >> AREA_UNIT_SHIFT) << AREA_UNIT_SHIFT;
    tsp_size = (tsp_size >> AREA_UNIT_SHIFT) << AREA_UNIT_SHIFT;
    kmiDeviceExtension.isp_size = isp_size;
    kmiDeviceExtension.tsp_size = tsp_size;
    object_offset = region_size;
    isp_offset = object_offset + object_size;
    tsp_offset = isp_offset + isp_size;
    for (i = 0; i < 2; i++) {
        kmiDeviceExtension.ta_layout[i].region_array = i * BANK_STEP;
        kmiDeviceExtension.ta_layout[i].object_list =
            object_offset + (i * BANK_STEP);
        kmiDeviceExtension.ta_layout[i].isp_params =
            isp_offset + (i * BANK_STEP);
        kmiDeviceExtension.ta_layout[i].tsp_params =
            tsp_offset + (i * BANK_STEP);
        kmiDeviceExtension.bank_limit[i] = BANK0_LIMIT - (i * BANK_STEP);
    }

    kmiDeviceExtension.latency_model = KM_LATENCYMODEL_3V;
    kmiDeviceExtension.vertex_buffer_model = KM_VERTEXBUFMODEL_NORMAL;
    kmiDeviceExtension.slot_state[0] = SLOT_FILLING;
    kmiDeviceExtension.slot_state[1] = SLOT_FREE;
    kmiDeviceExtension.slot_state[2] = SLOT_FREE;
    kmiDeviceExtension.slot_state[3] = SLOT_FREE;
    kmiDeviceExtension.write_slot = 0;
    kmiDeviceExtension.render_slot = 0;
    kmiDeviceExtension.ta_slot = 0;
    kmiDeviceExtension.frame_dma = 0;
    kmiDeviceExtension.common_modifier = 0;
    kmiDeviceExtension.frame_dma_wait = 1;
    kmiDeviceExtension.vertex_base =
        kmiGetProfileInt("VertexBuffer", "BufferBase", 0xacc00000);
    kmiDeviceExtension.vertex_size =
        kmiGetProfileInt("VertexBuffer", "BufferSize", 0x400000);
    kmiDeviceExtension.polling_ta =
        kmiGetProfileInt("RENDER", "PoolingTAStatus", 0);
    kmiDeviceExtension.render_timeout =
        kmiGetProfileInt("RENDER", "RenderTimeOut", 10);
    kmiDeviceExtension.vertex_timeout =
        kmiGetProfileInt("RENDER", "VertexTimeOut", 10);
    kmiDeviceExtension.vsync_timeout =
        kmiGetProfileInt("RENDER", "VSYNCTimeOut", 10);
    kmiDeviceExtension.another_modifier = 0;
    kmiDeviceExtension.another_modifier_list = KM_OPAQUE_MODIFIER;
    kmiDeviceExtension.ta_options = 15;
    /* the OR adds no bits. it stands for the original's load and store of
     * ta_options, which kmiDeviceExtension's volatile keeps */
    kmiDeviceExtension.ta_options |= 0;
    kmiDeviceExtension.field_offset[0] = 0;
    kmiDeviceExtension.field_offset[1] = 0;
    kmiInitTimer();
    /* the loop keeps this last call a JSR, with the epilogue after it, as in
     * the original. SHC can make a function's last call a jump instead */
    do {
        kmiInitRenderer();
    } while (0);
}

void kmiReleaseHardware(void)
{
    if (kmiHardwareResource) {
        kmiUnloadDevice();
        kmiHardwareResource = 0;
    }
}

void kmiInitializeHardware(void)
{
    kmiModuleInitialize();
    kmiInitializeDevice();
    kmiInitializeTA();
    kmiFBinit();
    kmiInitInterrupt();
    kmiInitializeFog();
    kmiDeviceExtension.ta_buffer_size = 0x100000;
    kmiDeviceExtension.tiles_x = 0;
    kmiDeviceExtension.tiles_y = 0;
    kmiDeviceExtension.dummy_translucent = 0;
    kmiSetTAEnvironment(
        kmiDeviceExtension.ta_layout[0].region_array >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].object_list >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].isp_params >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].tsp_params >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_options, 0);
}

KMINT32 kmiVerifyWriteRegister(KMDWORD reg, KMDWORD data)
{
    return kmiWriteRegister(reg, data);
}

void kmiWaitAccurate(KMFLOAT seconds)
{
    volatile KMDWORD count;

    for (count = 0; count < (KMDWORD)(KMINT32)(seconds * PASSES_PER_SECOND);
         count++) {
    }
}

void kmiFatalErrorEntry(KMDWORD code)
{
    kmiDeviceExtension.callback[FATAL_ERROR_CALLBACK].function((void *)code);
}
