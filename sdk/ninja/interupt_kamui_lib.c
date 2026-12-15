/* Kamui's interrupt handler. Kamui writes each frame's lists into one of
 * KMI_SLOTS frame slots. the frame then passes through stages, which slot_state
 * records. the tile accelerator takes its lists, and the renderer draws it into
 * a frame buffer. the display then shows it. the handler marks a stage done
 * when the chip signals its end. at each vertical blank that count_down and
 * time_out_slots let through, it moves the slots on.
 *
 * slot i uses ta_bank[i & 1], and frame buffer i & 1 but under FLICKER_FREE.
 * under FLICKER_FREE each field has a frame buffer of its own */
#include <kamui.h>

/* the system bus's interrupt status registers: INT_STATUS for normal
 * interrupts, and INT_STATUS_ERROR for errors. a set bit marks an interrupt
 * pending, and writing 1 to the bit clears it */
#define INT_STATUS (*(volatile KMDWORD *)0xa05f6900)
#define INT_RENDER_END 0x07 /* a render's end bits: video, ISP and TSP */
#define INT_RENDER_END_TSP 0x04
#define INT_VBLANK_IN 0x08
#define INT_HBLANK_IN 0x20
#define INT_YUV_END 0x40
#define INT_OPAQUE_END 0x80
#define INT_OPAQUE_MODIFIER_END 0x100
#define INT_TRANS_END 0x200
#define INT_TRANS_MODIFIER_END 0x400
#define INT_DMA2_END 0x80000
#define INT_PUNCHTHROUGH_END 0x200000
#define INT_STATUS_ERROR (*(volatile KMDWORD *)0xa05f6908)
#define INT_STRIP_OVERRUN 0x02
#define INT_ISP_OVERFLOW 0x04
#define INT_OL_OVERFLOW 0x08

/* the video chip's registers */
#define SOFT_RESET (*(volatile KMDWORD *)0xa05f8008)
#define START_RENDER (*(volatile KMDWORD *)0xa05f8014)
#define PARAM_BASE (*(volatile KMDWORD *)0xa05f8020)
#define REGION_BASE (*(volatile KMDWORD *)0xa05f802c)
#define FB_READ_CONTROL (*(volatile KMDWORD *)0xa05f8044)
#define FB_WRITE_CONTROL (*(volatile KMDWORD *)0xa05f8048)
#define FB_WRITE_STRIDE (*(volatile KMDWORD *)0xa05f804c)
#define FB_READ_START1 (*(volatile KMDWORD *)0xa05f8050)
#define FB_READ_START2 (*(volatile KMDWORD *)0xa05f8054)
#define FB_WRITE_START (*(volatile KMDWORD *)0xa05f8060)
#define FB_CLIP_X (*(volatile KMDWORD *)0xa05f8068)
#define FB_CLIP_Y (*(volatile KMDWORD *)0xa05f806c)
#define BACKGROUND_DEPTH (*(volatile KMDWORD *)0xa05f8088)
#define BACKGROUND_TAG (*(volatile KMDWORD *)0xa05f808c)
#define VIDEO_CONTROL (*(volatile KMDWORD *)0xa05f80e8)
#define SCALER_CONTROL (*(volatile KMDWORD *)0xa05f80f4)
#define SCALER_INTERLACE 0x20000
#define SCALER_FIELD 0x40000
#define SYNC_STATUS (*(volatile KMDWORD *)0xa05f810c)
#define SYNC_FIELD 0x400
#define SYNC_FIELD_SHIFT 10
#define TA_OL_BASE (*(volatile KMDWORD *)0xa05f8124)
#define TA_ISP_BASE (*(volatile KMDWORD *)0xa05f8128)
#define TA_OL_LIMIT (*(volatile KMDWORD *)0xa05f812c)
#define TA_ISP_LIMIT (*(volatile KMDWORD *)0xa05f8130)
#define TA_ISP_CURRENT (*(volatile KMDWORD *)0xa05f8138)
#define TA_LIST_INIT (*(volatile KMDWORD *)0xa05f8144)
#define TA_NEXT_OPB_INIT (*(volatile KMDWORD *)0xa05f8164)

/* FB_READ_CONTROL's bit that turns the display's frame buffer reads on */
#define FB_READ_ON 1

/* the CPU's timer 0 count, which counts down */
#define TCNT0 (*(volatile KMDWORD *)0xffd8000c)
/* DMA channel 2's control register, and its bits that enable the channel and
 * flag the end of its transfer */
#define CHCR2 (*(volatile KMDWORD *)0xffa0002c)
#define CHCR_ENABLE 0x1
#define CHCR_TRANSFER_END 0x2

/* video memory's 32-bit view, through the uncached area */
#define VIEW_32BIT 0xa5000000UL
/* the tile accelerator's polygon input, as a DMA target */
#define TA_INPUT 0x10000000UL
/* the size in bytes of the end-of-list parameter that follows each list */
#define END_OF_LIST 32

/* a list type in bits 24 to 27 of a parameter control word, and the mask of
 * those bits */
#define LIST_TYPE(type) ((KMDWORD)(type) << 24)
#define LIST_TYPE_MASK 0x0f000000

/* lists_sent's and lists_done's bit for a ListType */
#define LIST_BIT(type) (1 << (type))

/* the region array order ta_options asks for, as kmiSetTAEnvironment chooses
 * it: BY_COLUMNS while OPTION_BY_COLUMNS is set, else BY_ROWS. the complement
 * gives it, since BY_COLUMNS is 0, and BY_ROWS and OPTION_BY_COLUMNS are 1 */
#define REGION_ORDER (~kmiDeviceExtension.ta_options & OPTION_BY_COLUMNS)

/* callback_pending's bits, by the callback each runs */
#define RUN_END_RENDER (1 << END_RENDER_CALLBACK)
#define RUN_VSYNC (1 << VSYNC_CALLBACK)
#define RUN_HSYNC (1 << HSYNC_CALLBACK)
#define RUN_STRIP_OVERRUN (1 << STRIP_OVERRUN_CALLBACK)
#define RUN_END_VERTEX (1 << END_VERTEX_CALLBACK)
#define RUN_END_YUV (1 << END_YUV_CALLBACK)

#define LIST_SIZE(type, slot)                                                  \
    (((volatile KMDWORD *)kmiDeviceExtension.list_size[type])[slot])
#define LIST_START(type, slot)                                                 \
    (((PKMDWORD volatile *)kmiDeviceExtension.list_start.row[type])[slot])
/* the most checks of time_out_slots that may find a render into a texture
 * unfinished. the check that takes hold_wait past it restores the frame
 * buffer's write registers */
#define TEXTURE_TIMEOUT 16

/* the words of background_packet that kmiFinalizeRender copies */
#define PACKET_WORDS 48

/* BACKGROUND_TAG's fields. TAG_SKIP is the bits the tag takes from
 * background_skip, in place. from bit 3 the tag holds the word offset of the
 * plane's packet in the ISP parameters. TAG_OFFSET makes that field from a byte
 * offset */
#define TAG_SKIP 0xff000000
#define TAG_OFFSET(bytes) ((bytes) << 1 & 0x00fffff8)

/* grow's areas, the bytes it moves a bank's limits by, and its bounds on the
 * object lists */
#define ISP_PARAMS 0
#define OBJECT_LISTS 1
#define ISP_STEP 0x2000
#define OL_STEP 0x800
#define OL_FLOOR 0x140
#define OL_OVERFLOW_LIMIT 10
/* the bytes grow keeps between a bank's isp_limit and its ol_limit. on a chip
 * without KMI_CAP_ISP_CURRENT, kmiFinalizeRender copies the background packet
 * to isp_limit, into that gap */
#define LIMIT_GAP (PACKET_WORDS * 4)

/* set when time_out_slots holds the slots for a stage under way. count_down
 * then lets the next blank it counts through to check again, even before the
 * countdown runs out */
static KMDWORD slot_busy;
/* the port reads these counts outside the interrupt handler, so it declares
 * them volatile */
#ifdef NONMATCHING
volatile struct kmi_interrupt_statistics kmiIntStatisticData;
#else
struct kmi_interrupt_statistics kmiIntStatisticData;
#endif

/* how many renders time_out_slots has stopped under a nonzero render_timeout
 * since a render last ended. nothing reads the count */
static KMDWORD renders_stopped;
/* set by start_render, and cleared by each strip overrun. so the first strip
 * overrun after start_render runs no callback, and each later one does. a
 * render into a texture doesn't set it */
static KMINT32 render_started;
/* the field the last vertical blank began, 0 or 1. on a chip with
 * KMI_CAP_SYNC_STATUS, vblank_in reads it from SYNC_STATUS. on any other,
 * vblank_in flips field_toggle and copies field_toggle into field */
static KMDWORD field;
static KMDWORD field_toggle = 1;

#ifdef DREAMCAST
/* clear slot_busy. with vsync_wait 0, the countdown runs out at every blank
 * it counts, so count_down never clears slot_busy. once vsync_wait grows, a
 * stale slot_busy would let a blank through early */
void kmiClearVsyncRetry(void)
{
    slot_busy = 0;
}
#endif

void kmiInitInterrupt(void)
{
    KMDWORD i;

    kmiRegisterPhIntHandler(kmiInterruptHandlerSH);
    kmiDeviceExtension.unk_1ec = 0;
    kmiDeviceExtension.callback_pending = 0;
    kmiDeviceExtension.texture_render = 0;
    kmiDeviceExtension.slots_held = 0;
    kmiIntStatisticData.render_wait = 0;
    kmiIntStatisticData.ta_wait = 0;
    kmiIntStatisticData.render_timeouts = 0;
    kmiIntStatisticData.ta_timeouts = 0;
    kmiIntStatisticData.ol_overflow_wait = 0;
    kmiIntStatisticData.isp_overflow_wait = 0;
    kmiIntStatisticData.hold_wait = 0;
    kmiIntStatisticData.ol_overflows = 0;
    kmiIntStatisticData.isp_overflows = 0;
    renders_stopped = 0;
    slot_busy = 0;
    for (i = 0; i < KMI_LISTS; i++) {
        kmiIntStatisticData.list_max[i] = 0;
    }
}

/* point the display at the first slot that is SLOT_RENDERED or SLOT_OVERFLOW,
 * and mark it SLOT_SHOWN. under FLICKER_FREE each field reads its own frame
 * buffer. otherwise both fields read the slot's, unless strip_buffer is 1,
 * which leaves the read starts as they are. a display_changed of 1 also sends
 * video_control and fb_read_control to their registers, and is cleared */
static void show_rendered_frame(void)
{
    int i;

    for (i = 0; i < KMI_SLOTS; i++) {
        if (kmiDeviceExtension.slot_state[i] == SLOT_RENDERED ||
            kmiDeviceExtension.slot_state[i] == SLOT_OVERFLOW) {
#ifdef DREAMCAST
            if (kmiDeviceExtension.slot_state[i] == SLOT_RENDERED) {
                kmiIntStatisticData.shown++;
            }
#endif
            kmiDeviceExtension.slot_state[i] = SLOT_SHOWN;
            if (FLICKER_FREE) {
                FB_READ_START1 = kmiDeviceExtension.fb_start[0] +
                                 kmiDeviceExtension.field_offset[0];
                FB_READ_START2 = kmiDeviceExtension.fb_start[1] +
                                 kmiDeviceExtension.field_offset[1];
            } else if (kmiDeviceExtension.strip_buffer != 1) {
                FB_READ_START1 = kmiDeviceExtension.fb_start[i & 1] +
                                 kmiDeviceExtension.field_offset[0];
                FB_READ_START2 = kmiDeviceExtension.fb_start[i & 1] +
                                 kmiDeviceExtension.field_offset[1];
            }
            /* @bug slot_state[i] is SLOT_SHOWN by now, so the test never sees
             * SLOT_OVERFLOW. a pending display change goes out at an overflowed
             * slot too */
            if (kmiDeviceExtension.slot_state[i] != SLOT_OVERFLOW &&
                kmiDeviceExtension.display_changed == 1) {
                VIDEO_CONTROL = kmiDeviceExtension.video_control;
                FB_READ_CONTROL = kmiDeviceExtension.fb_read_control;
                kmiDeviceExtension.display_changed = 0;
            }
            break;
        }
    }
}

/* hand the first SLOT_READY slot to the tile accelerator, if it is idle. the
 * call resets the tile accelerator and sets it up for the slot's bank. it then
 * queues each nonempty list by DMA, with the list's end-of-list parameter.
 * while common_modifier is 1, the common modifier data goes ahead of each
 * modifier list. it returns 0 when a request finds the DMA queue full,
 * and else 1. a 0 leaves the slot SLOT_IN_TA and ta_busy set. the failed
 * request's list and those after it go unsent */
static int start_ta_transfer(void)
{
    int i;
    int bank;
    KMSTATUS result;
    KMDWORD *handle;

    for (i = 0; i < KMI_SLOTS; i++) {
        if (kmiDeviceExtension.slot_state[i] == SLOT_READY &&
            kmiDeviceExtension.ta_busy == 0) {
            kmiDeviceExtension.ta_busy = 1;
            kmiDeviceExtension.slot_state[i] = SLOT_IN_TA;
            kmiDeviceExtension.ta_slot = i;
            bank = i & 1;
            kmiIntStatisticData.ta_start = (unsigned int)TCNT0;
            SOFT_RESET = RESET_TA;
            SOFT_RESET = 0;
            TA_OL_BASE = kmiDeviceExtension.ta_bank[bank].ol_base;
            TA_OL_LIMIT = kmiDeviceExtension.ta_bank[bank].ol_limit;
            TA_ISP_BASE = kmiDeviceExtension.ta_bank[bank].isp_base;
            TA_ISP_LIMIT = kmiDeviceExtension.ta_bank[bank].isp_limit;
            TA_NEXT_OPB_INIT = kmiDeviceExtension.ta_bank[bank].next_opb_init;
            TA_LIST_INIT = INIT_LISTS;
            (void)TA_LIST_INIT;
            kmiDeviceExtension.lists_sent = 0;
            kmiDeviceExtension.lists_done = 0;
            kmiIntStatisticData.ta_wait = 0;
            if (LIST_SIZE(KM_OPAQUE_POLYGON, i)) {
                kmiDeviceExtension.lists_sent |= LIST_BIT(KM_OPAQUE_POLYGON);
                result = kmiDMAtoTARequest(
                    TA_INPUT, LIST_START(KM_OPAQUE_POLYGON, i),
                    LIST_SIZE(KM_OPAQUE_POLYGON, i) + END_OF_LIST,
                    DMA_SOURCE_UP, &handle);
                if (result == DMA_QUEUE_FULL) {
                    return 0;
                }
            }
            if (LIST_SIZE(KM_OPAQUE_MODIFIER, i)) {
                kmiDeviceExtension.lists_sent |= LIST_BIT(KM_OPAQUE_MODIFIER);
                if (kmiDeviceExtension.common_modifier == 1) {
                    *kmiDeviceExtension.common_modifier_data =
                        (*kmiDeviceExtension.common_modifier_data &
                         ~LIST_TYPE_MASK) |
                        LIST_TYPE(KM_OPAQUE_MODIFIER);
                    result = kmiDMAtoTARequest(
                        TA_INPUT, kmiDeviceExtension.common_modifier_data,
                        kmiDeviceExtension.common_modifier_size, DMA_SOURCE_UP,
                        &handle);
                    if (result == DMA_QUEUE_FULL) {
                        return 0;
                    }
                }
                result = kmiDMAtoTARequest(
                    TA_INPUT, LIST_START(KM_OPAQUE_MODIFIER, i),
                    LIST_SIZE(KM_OPAQUE_MODIFIER, i) + END_OF_LIST,
                    DMA_SOURCE_UP, &handle);
                if (result == DMA_QUEUE_FULL) {
                    return 0;
                }
            }
            if (LIST_SIZE(KM_TRANS_POLYGON, i)) {
                kmiDeviceExtension.lists_sent |= LIST_BIT(KM_TRANS_POLYGON);
                result = kmiDMAtoTARequest(
                    TA_INPUT, LIST_START(KM_TRANS_POLYGON, i),
                    LIST_SIZE(KM_TRANS_POLYGON, i) + END_OF_LIST, DMA_SOURCE_UP,
                    &handle);
                if (result == DMA_QUEUE_FULL) {
                    return 0;
                }
            }
            if (LIST_SIZE(KM_TRANS_MODIFIER, i)) {
                kmiDeviceExtension.lists_sent |= LIST_BIT(KM_TRANS_MODIFIER);
                if (kmiDeviceExtension.common_modifier == 1) {
                    *kmiDeviceExtension.common_modifier_data =
                        (*kmiDeviceExtension.common_modifier_data &
                         ~LIST_TYPE_MASK) |
                        LIST_TYPE(KM_TRANS_MODIFIER);
                    result = kmiDMAtoTARequest(
                        TA_INPUT, kmiDeviceExtension.common_modifier_data,
                        kmiDeviceExtension.common_modifier_size, DMA_SOURCE_UP,
                        &handle);
                    if (result == DMA_QUEUE_FULL) {
                        return 0;
                    }
                }
                result = kmiDMAtoTARequest(
                    TA_INPUT, LIST_START(KM_TRANS_MODIFIER, i),
                    LIST_SIZE(KM_TRANS_MODIFIER, i) + END_OF_LIST,
                    DMA_SOURCE_UP, &handle);
                if (result == DMA_QUEUE_FULL) {
                    return 0;
                }
            }
            if (LIST_SIZE(KM_PUNCHTHROUGH_POLYGON, i)) {
                kmiDeviceExtension.lists_sent |=
                    LIST_BIT(KM_PUNCHTHROUGH_POLYGON);
                result = kmiDMAtoTARequest(
                    TA_INPUT, LIST_START(KM_PUNCHTHROUGH_POLYGON, i),
                    LIST_SIZE(KM_PUNCHTHROUGH_POLYGON, i) + END_OF_LIST,
                    DMA_SOURCE_UP, &handle);
                if (result == DMA_QUEUE_FULL) {
                    return 0;
                }
            }
            return 1;
        }
    }
    return 1;
}

/* render the first SLOT_TA_DONE slot, if the renderer is idle. if
 * regions_stale marks the slot's bank, the call first rebuilds its region array
 * and clears the mark. the render's target is the bank's frame buffer, or under
 * FLICKER_FREE the current field's. strip_buffer 1 leaves FB_WRITE_START as it
 * is */
static void start_render(void)
{
    int i;
    int bank;

    for (i = 0; i < KMI_SLOTS; i++) {
        if (kmiDeviceExtension.slot_state[i] == SLOT_TA_DONE &&
            kmiDeviceExtension.render_busy == 0) {
            bank = i & 1;
            if (kmiDeviceExtension.regions_stale & (bank + 1)) {
                kmiCreateRegionArray(kmiDeviceExtension.tiles_x,
                                     kmiDeviceExtension.tiles_y, 0, 1, bank,
                                     REGION_ORDER);
                kmiDeviceExtension.regions_stale =
                    kmiDeviceExtension.regions_stale & ~(bank + 1) & BOTH_BANKS;
            }
            kmiDeviceExtension.render_busy = 1;
            kmiDeviceExtension.slot_state[i] = SLOT_RENDERING;
            if (kmiDeviceExtension.capabilities & KMI_CAP_RESET_BEFORE_RENDER) {
                SOFT_RESET = RESET_RENDERER;
                SOFT_RESET = 0;
            }
            REGION_BASE = kmiDeviceExtension.ta_bank[bank].region_base;
            PARAM_BASE = kmiDeviceExtension.ta_bank[bank].isp_base;
            if (kmiDeviceExtension.strip_buffer != 1) {
                if (FLICKER_FREE) {
                    FB_WRITE_START = kmiDeviceExtension.fb_start[field];
                } else {
                    FB_WRITE_START = kmiDeviceExtension.fb_start[bank];
                }
            }
            BACKGROUND_TAG = kmiDeviceExtension.background_tag;
            BACKGROUND_DEPTH = kmiDeviceExtension.background_depth & ~15;
            FB_CLIP_X = kmiDeviceExtension.fb_clip_x;
            FB_CLIP_Y = kmiDeviceExtension.fb_clip_y;
            FB_WRITE_STRIDE = kmiDeviceExtension.fb_write_stride;
            FB_WRITE_CONTROL = kmiDeviceExtension.fb_write_control;
            kmiIntStatisticData.render_wait = 0;
            if ((kmiDeviceExtension.display_mode &
                 ~(KM_PAL | KM_DSPMODE_WIDTH_640)) == KM_DSPMODE_HEIGHT_480) {
                if (field == 0) {
                    SCALER_CONTROL =
                        kmiDeviceExtension.scaler_control | SCALER_INTERLACE;
                } else {
                    SCALER_CONTROL = kmiDeviceExtension.scaler_control |
                                     SCALER_INTERLACE | SCALER_FIELD;
                }
            }
            kmiIntStatisticData.render_start = (unsigned int)TCNT0;
            kmiDeviceExtension.render_slot = i;
            render_started = 1;
            START_RENDER = 0xffffffff;
            break;
        }
    }
}

#pragma inline(count_down, time_out_slots)

/* take a vertical blank off vsync_remaining. it returns 1 to hold the slots,
 * and 0 to let the blank through to time_out_slots. a count that falls below 0
 * starts over at vsync_wait, and gives 0. any other count gives 1, but while
 * slot_busy is set it gives 0 and clears slot_busy. in an interlaced mode, a
 * blank that begins field 1 isn't counted, and gives 1 */
static int count_down(void)
{
    int wait;

    if ((kmiDeviceExtension.display_mode & KM_DSPMODE_INTERLACE) ==
        KM_DSPMODE_INTERLACE) {
        if (field == 1) {
            wait = 1;
            return wait;
        }
    }
    kmiDeviceExtension.vsync_remaining--;
    if (kmiDeviceExtension.vsync_remaining >= 0) {
        if (slot_busy != 0) {
            wait = 0;
            slot_busy = 0;
        } else {
            wait = 1;
        }
    } else {
        kmiDeviceExtension.vsync_remaining = kmiDeviceExtension.vsync_wait;
        wait = 0;
    }
    return wait;
}

/* the timeout check, at each vertical blank that count_down lets through. it
 * returns 1 to hold the slots, and 0 to let them move.
 *
 * while slots_held is set, it returns 1 and checks nothing. while a frame
 * renders into a texture, it returns 1, and hold_wait counts the check. the
 * check that takes hold_wait past TEXTURE_TIMEOUT clears render_busy and
 * hold_wait, and restores the frame buffer's write registers.
 *
 * otherwise the call checks each slot in an even state, a stage under way. a
 * slot in SLOT_FILLING or SLOT_IN_TA sets slot_busy and holds the slots. so
 * does a slot in SLOT_RENDERING while render_timeout is nonzero. such a slot
 * holds them at the check that stops its stage too. render_busy still set after
 * the checks also holds them.
 *
 * with render_timeout 0, the call stops a render at the first check that finds
 * it unfinished. with a nonzero render_timeout, it stops one once more than
 * render_timeout checks have found it unfinished. that second kind of stop also
 * resets the SDRAM interface, with the display's frame buffer reads off. it
 * then rebuilds both banks' region arrays. a stopped render resets the
 * renderer, and its slot becomes SLOT_RENDERED. a transfer to the tile
 * accelerator is stopped once more than vertex_timeout checks have found it
 * unfinished. kmiDMAHazardReset stops its DMA, and the slot becomes
 * SLOT_FREE */
static int time_out_slots(void)
{
    int i;
    int busy;

    busy = 0;
    if (kmiDeviceExtension.slots_held != 0) {
        return 1;
    }
    if (kmiDeviceExtension.texture_render != 0) {
        kmiIntStatisticData.hold_wait++;
        if (kmiIntStatisticData.hold_wait > TEXTURE_TIMEOUT) {
            FB_WRITE_CONTROL = kmiDeviceExtension.fb_write_control;
            FB_WRITE_STRIDE = kmiDeviceExtension.fb_write_stride;
            FB_CLIP_X = kmiDeviceExtension.fb_clip_x;
            FB_CLIP_Y = kmiDeviceExtension.fb_clip_y;
            kmiDeviceExtension.render_busy = 0;
            kmiIntStatisticData.hold_wait = 0;
        }
        busy = 1;
        return busy;
    }
    do {
    } while (0);
    for (i = 0; i < KMI_SLOTS; i++) {
        if (kmiDeviceExtension.slot_state[i] < 0) {
            continue;
        } else if (!(kmiDeviceExtension.slot_state[i] & 1)) {
            if (kmiDeviceExtension.render_timeout == 0) {
                if (kmiDeviceExtension.slot_state[i] == SLOT_RENDERING) {
                    kmiDeviceExtension.slot_state[i] = SLOT_RENDERED;
                    if (kmiDeviceExtension.render_busy != 0) {
                        kmiIntStatisticData.render_timeouts++;
                    }
                    kmiDeviceExtension.render_busy = 0;
                    SOFT_RESET = RESET_RENDERER;
                    SOFT_RESET = 0;
                } else {
                    slot_busy = 1;
                    busy = 1;
                    if (kmiDeviceExtension.slot_state[i] == SLOT_IN_TA) {
                        kmiIntStatisticData.ta_wait++;
                        if (kmiIntStatisticData.ta_wait >
                            (KMDWORD)kmiDeviceExtension.vertex_timeout) {
                            kmiIntStatisticData.ta_timeouts++;
                            kmiDMAHazardReset();
                            kmiDeviceExtension.slot_state[i] = SLOT_FREE;
                            kmiDeviceExtension.ta_busy = 0;
                            kmiIntStatisticData.ta_wait = 0;
                        }
                    }
                }
            } else {
                slot_busy = 1;
                busy = 1;
                if (kmiDeviceExtension.slot_state[i] == SLOT_RENDERING) {
                    kmiIntStatisticData.render_wait++;
                    if (kmiIntStatisticData.render_wait >
                        (KMDWORD)kmiDeviceExtension.render_timeout) {
                        kmiIntStatisticData.render_timeouts++;
                        FB_READ_CONTROL =
                            kmiDeviceExtension.fb_read_control & ~FB_READ_ON;
                        SOFT_RESET = RESET_RENDERER | RESET_SDRAM;
                        SOFT_RESET = 0;
                        FB_READ_CONTROL = kmiDeviceExtension.fb_read_control;
                        kmiCreateRegionArray(kmiDeviceExtension.tiles_x,
                                             kmiDeviceExtension.tiles_y, 0, 1,
                                             0, REGION_ORDER);
                        kmiCreateRegionArray(kmiDeviceExtension.tiles_x,
                                             kmiDeviceExtension.tiles_y, 0, 1,
                                             1, REGION_ORDER);
                        kmiDeviceExtension.slot_state[i] = SLOT_RENDERED;
                        kmiDeviceExtension.render_busy = 0;
                        renders_stopped++;
                        kmiIntStatisticData.render_wait = 0;
                    }
                }
                if (kmiDeviceExtension.slot_state[i] == SLOT_IN_TA) {
                    kmiIntStatisticData.ta_wait++;
                    if (kmiIntStatisticData.ta_wait >
                        (KMDWORD)kmiDeviceExtension.vertex_timeout) {
                        kmiIntStatisticData.ta_timeouts++;
                        kmiDMAHazardReset();
                        kmiDeviceExtension.slot_state[i] = SLOT_FREE;
                        kmiDeviceExtension.ta_busy = 0;
                        kmiIntStatisticData.ta_wait = 0;
                    }
                }
            }
        }
    }
    busy |= kmiDeviceExtension.render_busy;
    return busy;
}

/* at a vertical blank where count_down and time_out_slots let the slots move,
 * move them on and clear flip_pending. it returns 0, or
 * KMI_FATAL_DMA_QUEUE_FULL when start_ta_transfer finds the DMA queue full.
 * that result leaves start_render uncalled and flip_pending as it was */
static int vblank_in(void)
{
    INT_STATUS = INT_VBLANK_IN;
    kmiDeviceExtension.callback_pending |= RUN_VSYNC;
    kmiDeviceExtension.vsync_count++;
#ifdef DREAMCAST
    kmiIntStatisticData.blanks++;
#endif
    if (kmiDeviceExtension.capabilities & KMI_CAP_SYNC_STATUS) {
        field = (SYNC_STATUS & SYNC_FIELD) >> SYNC_FIELD_SHIFT;
    } else {
        field_toggle = (field_toggle + 1) & 1;
        field = field_toggle;
    }
    if (count_down() == 0) {
        if (time_out_slots() == 0) {
            show_rendered_frame();
            if (start_ta_transfer() == 0) {
                return KMI_FATAL_DMA_QUEUE_FULL;
            }
            start_render();
            kmiDeviceExtension.flip_pending = 0;
        }
    }
    return 0;
}

/* finish ta_slot's transfer to the tile accelerator. the handler calls it once
 * lists_done matches lists_sent. the call marks the tile accelerator idle and
 * times the transfer.
 *
 * unless the slot is SLOT_FREE, the call records TA_ISP_CURRENT in the bank's
 * kmiIntStatisticData.isp_current, which grow reads. it copies the background
 * plane's packet to where the bank's ISP parameters end. they end at
 * TA_ISP_CURRENT on a chip with KMI_CAP_ISP_CURRENT, and otherwise at the
 * bank's isp_limit. background_tag then points at the copy. outside a render
 * into a texture, the slot becomes SLOT_TA_DONE, and the END_VERTEX_CALLBACK
 * callback is left pending */
void kmiFinalizeRender(void)
{
    KMDWORD *destination;
    volatile KMUINT32 *source;
    int n;

    if (kmiDeviceExtension.slot_state[kmiDeviceExtension.ta_slot] !=
        SLOT_FREE) {
        if (kmiDeviceExtension.texture_render == 0) {
            kmiDeviceExtension.callback_pending |= RUN_END_VERTEX;
            kmiDeviceExtension.slot_state[kmiDeviceExtension.ta_slot] =
                SLOT_TA_DONE;
        }
        if (kmiDeviceExtension.capabilities & KMI_CAP_ISP_CURRENT) {
            destination = (KMDWORD *)TA_ISP_CURRENT;
        } else {
            destination = (KMDWORD *)kmiDeviceExtension
                              .ta_bank[kmiDeviceExtension.ta_slot & 1]
                              .isp_limit;
        }
        kmiIntStatisticData.isp_current[kmiDeviceExtension.ta_slot & 1] =
            TA_ISP_CURRENT;
        kmiDeviceExtension.background_tag =
            (kmiDeviceExtension.background_skip & TAG_SKIP) |
            TAG_OFFSET(
                (KMDWORD)destination -
                kmiDeviceExtension.ta_bank[kmiDeviceExtension.ta_slot & 1]
                    .isp_base);
        source = (volatile KMUINT32 *)kmiDeviceExtension.background_packet;
        destination = (KMDWORD *)((KMDWORD)destination + VIEW_32BIT);
        for (n = 0; n < PACKET_WORDS; n++) {
            *destination++ = *source;
            source++;
        }
    }
    kmiDeviceExtension.ta_busy = 0;
    kmiIntStatisticData.ta_time = kmiIntStatisticData.ta_start - TCNT0;
}

/* give area more room in each bank, bank 0 first. a bank's isp_limit and
 * ol_limit move together, LIMIT_GAP bytes apart. nothing reads grow's result,
 * which is always 0.
 *
 * for ISP_PARAMS, a bank has room while its ol_limit plus ISP_STEP stays below
 * ol_base. grow moves such a bank's limits up ISP_STEP bytes and zeroes
 * isp_overflow_wait. for a bank without room, it calls
 * kmiFatalErrorEntry(KMI_FATAL_NO_ROOM) while isp_overflow_wait is above 0.
 * isp_overflow adds 1 to isp_overflow_wait before it calls grow. so bank 0
 * without room is fatal. bank 1 without room is fatal only when bank 0 had none
 * either.
 *
 * for OBJECT_LISTS, a bank has room while its ol_limit less OL_STEP stays more
 * than OL_FLOOR bytes above isp_base. grow zeroes ol_overflow_wait for such a
 * bank. it moves the bank's limits down OL_STEP bytes unless the bank's
 * kmiIntStatisticData.isp_current has reached the moved ol_limit. for a bank
 * without room, it calls kmiFatalErrorEntry(KMI_FATAL_NO_ROOM) while
 * ol_overflow_wait is above OL_OVERFLOW_LIMIT */
static int grow(int area)
{
    int bank;

    switch (area) {
    case ISP_PARAMS:
        for (bank = 0; bank < 2; bank++) {
            if (kmiDeviceExtension.ta_bank[bank].isp_limit + ISP_STEP <
                kmiDeviceExtension.ta_bank[bank].ol_base - LIMIT_GAP) {
                kmiDeviceExtension.ta_bank[bank].isp_limit += ISP_STEP;
                kmiDeviceExtension.ta_bank[bank].ol_limit =
                    kmiDeviceExtension.ta_bank[bank].isp_limit + LIMIT_GAP;
                kmiIntStatisticData.isp_overflow_wait = 0;
            } else if (kmiIntStatisticData.isp_overflow_wait > 0) {
                kmiFatalErrorEntry(KMI_FATAL_NO_ROOM);
            }
        }
        break;
    case OBJECT_LISTS:
        for (bank = 0; bank < 2; bank++) {
            if (kmiDeviceExtension.ta_bank[bank].ol_limit - OL_STEP >
                kmiDeviceExtension.ta_bank[bank].isp_base + OL_FLOOR) {
                if (kmiIntStatisticData.isp_current[bank] <
                    kmiDeviceExtension.ta_bank[bank].ol_limit - OL_STEP) {
                    kmiDeviceExtension.ta_bank[bank].ol_limit -= OL_STEP;
                    kmiDeviceExtension.ta_bank[bank].isp_limit =
                        kmiDeviceExtension.ta_bank[bank].ol_limit - LIMIT_GAP;
                }
                kmiIntStatisticData.ol_overflow_wait = 0;
            } else if (kmiIntStatisticData.ol_overflow_wait >
                       OL_OVERFLOW_LIMIT) {
                kmiFatalErrorEntry(KMI_FATAL_NO_ROOM);
            }
        }
        break;
    }
    return 0;
}

static int isp_overflow(void)
{
    INT_STATUS_ERROR = INT_ISP_OVERFLOW;
    kmiIntStatisticData.isp_overflows++;
    kmiDeviceExtension.slot_state[kmiDeviceExtension.ta_slot] = SLOT_OVERFLOW;
    if (kmiDeviceExtension.opb_downward == 1) {
        kmiIntStatisticData.isp_overflow_wait++;
        grow(ISP_PARAMS);
    }
    return 0;
}

static int ol_overflow(void)
{
    INT_STATUS_ERROR = INT_OL_OVERFLOW;
    kmiIntStatisticData.ol_overflows++;
    if (kmiDeviceExtension.opb_downward == 1) {
        kmiIntStatisticData.ol_overflow_wait++;
        grow(OBJECT_LISTS);
    }
    return 0;
}

static int strip_overrun(void)
{
    INT_STATUS_ERROR = INT_STRIP_OVERRUN;
    if (render_started == 0) {
        kmiDeviceExtension.callback_pending |= RUN_STRIP_OVERRUN;
    }
    render_started = 0;
    return 0;
}

KMINT32 kmiInterruptHandlerSH(void)
{
    KMDWORD status;
    int i;
    KMDWORD error;
    KMDWORD control;

    status = INT_STATUS;
    if (status & INT_VBLANK_IN) {
        for (;;) {
            error = vblank_in();
            if (!error) {
                break;
            }
            kmiFatalErrorEntry(error);
            break;
        }
    }
    if (status & INT_HBLANK_IN) {
        INT_STATUS = INT_HBLANK_IN;
        kmiDeviceExtension.callback_pending |= RUN_HSYNC;
    }
    if (status & INT_RENDER_END_TSP) {
        INT_STATUS = INT_RENDER_END;
        kmiDeviceExtension.render_busy = 0;
        kmiIntStatisticData.render_wait = 0;
        kmiIntStatisticData.render_time =
            kmiIntStatisticData.render_start - (unsigned int)TCNT0;
        if (kmiDeviceExtension.texture_render != 0) {
            kmiDeviceExtension.texture_render = 0;
            kmiIntStatisticData.hold_wait = 0;
            FB_WRITE_CONTROL = kmiDeviceExtension.fb_write_control;
            FB_WRITE_STRIDE = kmiDeviceExtension.fb_write_stride;
            FB_CLIP_X = kmiDeviceExtension.fb_clip_x;
            FB_CLIP_Y = kmiDeviceExtension.fb_clip_y;
        } else {
            kmiDeviceExtension.slot_state[kmiDeviceExtension.render_slot] =
                SLOT_RENDERED;
        }
        kmiDeviceExtension.callback_pending |= RUN_END_RENDER;
        renders_stopped = 0;
    }
    if (0) {
    }
    if (status & INT_DMA2_END) {
        control = CHCR2 & ~(CHCR_ENABLE | CHCR_TRANSFER_END);
        CHCR2 = control;
        INT_STATUS = INT_DMA2_END;
        if (0) {
            kmiFatalErrorEntry(control);
            kmiFatalErrorEntry(status);
        } else {
        }
        kmiExecuteDMAChain();
    }
    if (status & INT_YUV_END) {
        INT_STATUS = INT_YUV_END;
        kmiDeviceExtension.callback_pending |= RUN_END_YUV;
    }
    if (status & INT_OPAQUE_END) {
        INT_STATUS = INT_OPAQUE_END;
        kmiDeviceExtension.lists_done |= LIST_BIT(KM_OPAQUE_POLYGON);
        if (kmiDeviceExtension.lists_sent == kmiDeviceExtension.lists_done) {
            kmiFinalizeRender();
        }
    }
    if (status & INT_OPAQUE_MODIFIER_END) {
        INT_STATUS = INT_OPAQUE_MODIFIER_END;
        kmiDeviceExtension.lists_done |= LIST_BIT(KM_OPAQUE_MODIFIER);
        if (kmiDeviceExtension.lists_sent == kmiDeviceExtension.lists_done) {
            kmiFinalizeRender();
        }
    }
    if (status & INT_TRANS_END) {
        INT_STATUS = INT_TRANS_END;
        kmiDeviceExtension.lists_done |= LIST_BIT(KM_TRANS_POLYGON);
        if (kmiDeviceExtension.lists_sent == kmiDeviceExtension.lists_done) {
            kmiFinalizeRender();
        }
    }
    if (status & INT_TRANS_MODIFIER_END) {
        INT_STATUS = INT_TRANS_MODIFIER_END;
        kmiDeviceExtension.lists_done |= LIST_BIT(KM_TRANS_MODIFIER);
        if (kmiDeviceExtension.lists_sent == kmiDeviceExtension.lists_done) {
            kmiFinalizeRender();
        }
    }
    if (status & INT_PUNCHTHROUGH_END) {
        INT_STATUS = INT_PUNCHTHROUGH_END;
        kmiDeviceExtension.lists_done |= LIST_BIT(KM_PUNCHTHROUGH_POLYGON);
        if (kmiDeviceExtension.lists_sent == kmiDeviceExtension.lists_done) {
            kmiFinalizeRender();
        }
    }
    status = INT_STATUS_ERROR;
    if (status & INT_ISP_OVERFLOW) {
        error = isp_overflow();
        for (;;) {
            if (!error) {
                break;
            }
            kmiFatalErrorEntry(error);
            break;
        }
    }
    if (status & INT_OL_OVERFLOW) {
        for (;;) {
            error = ol_overflow();
            if (!error) {
                break;
            }
            kmiFatalErrorEntry(error);
            break;
        }
    }
    if (status & INT_STRIP_OVERRUN) {
        for (;;) {
            error = strip_overrun();
            if (!error) {
                break;
            }
            kmiFatalErrorEntry(error);
            break;
        }
    }
    for (i = 0; i < CALLBACKS; i++) {
        if (kmiDeviceExtension.callback_pending & (1 << i)) {
            kmiDeviceExtension.callback_pending &= ~(1 << i);
            kmiExCallBackFunc(kmiDeviceExtension.callback[i].function,
                              kmiDeviceExtension.callback[i].argument);
        }
        /* NOLINTNEXTLINE(readability-redundant-control-flow) */
        continue;
    }
    return 0;
}

void kmiDefaultInterruptHandler(KMINT32 event)
{
    kmiDeviceExtension.callback[event].function(
        kmiDeviceExtension.callback[event].argument);
}
