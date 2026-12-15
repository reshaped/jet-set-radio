/* Kamui's calls that close a frame's lists and render them, into the frame
 * buffers or into a texture */
#include <kamui.h>
#include <kmistat.h>
#include <machine.h>
#include <sg_xpt.h>

/* the store queue address control registers. bits 2 to 4 of each hold bits 26
 * to 28 of the addresses its queue writes to. QACR_AREA shifts an address's
 * bits there. SQ_BYTES bytes bound for address go into a queue at SQ_BASE |
 * (address & SQ_OFFSET). a prefetch there then sends them. bit 5 of address
 * picks the queue, so this file sets both registers alike */
#define QACR0 (*(volatile KMDWORD *)0xff000038)
#define QACR1 (*(volatile KMDWORD *)0xff00003c)
#define QACR_AREA(address) ((address) >> 24)
#define SQ_OFFSET 0x03ffffffUL
#define SQ_BASE 0xe0000000UL
#define SQ_BYTES 32

/* the CPU's timer 0 count, which counts down */
#define TCNT0 (*(volatile KMUINT32 *)0xffd8000c)

/* the video chip's registers, as offsets into its register block */
#define SOFT_RESET 0x008
#define START_RENDER 0x014
#define PARAM_BASE 0x020
#define REGION_BASE 0x02c
#define FB_WRITE_CONTROL 0x048
#define FB_WRITE_STRIDE 0x04c
#define FB_READ_START1 0x050
#define FB_READ_START2 0x054
#define FB_WRITE_START1 0x060
#define FB_WRITE_START2 0x064
#define FB_CLIP_X 0x068
#define FB_CLIP_Y 0x06c
#define BACKGROUND_DEPTH 0x088
#define BACKGROUND_TAG 0x08c
#define TEXTURE_CONTROL 0x0e4
#define TA_OL_BASE 0x124
#define TA_ISP_BASE 0x128
#define TA_OL_LIMIT 0x12c
#define TA_ISP_LIMIT 0x130
#define TA_LIST_INIT 0x144
#define TA_NEXT_OPB_INIT 0x164

/* FB_WRITE_CONTROL's pack mode field, and the mode's values for the three
 * formats a render into a texture writes */
#define FB_PACK 7
#define FB_PACK_RGB565 1
#define FB_PACK_ARGB4444 2
#define FB_PACK_ARGB1555 3

/* FB_WRITE_START1's bit that a render into a texture sets above the texture's
 * offset */
#define FB_WRITE_TEXTURE 0x01000000

/* FB_WRITE_STRIDE counts a line's bits in units of 1 << WRITE_STRIDE_SHIFT. a
 * render into a texture takes a line of 16-bit texels, 1 << TEXEL_SHIFT bits
 * each */
#define TEXEL_SHIFT 4
#define WRITE_STRIDE_SHIFT 6
/* FB_WRITE_STRIDE's value for a line of width 16-bit texels */
#define WRITE_STRIDE(width) ((width) << TEXEL_SHIFT >> WRITE_STRIDE_SHIFT)
/* the bytes of a 16-bit texel */
#define TEXEL_BYTES 2

/* vertex_buffer_model's bit that every NOBUF model sets */
#define NOBUF 0x20

/* the tile accelerator's polygon input, as a DMA target */
#define TA_INPUT 0x10000000UL
/* the size in bytes of the end-of-list parameter that follows each list */
#define END_OF_LIST 32

/* a list type in bits 24 to 27 of a parameter control word, and the mask of
 * those bits */
#define LIST_TYPE(type) ((KMDWORD)(type) << 24)
#define LIST_TYPE_MASK 0x0f000000

/* the bits a ListType's values take */
#define LIST_TYPE_BITS 7

/* lists_used's bit for a ListType */
#define LIST_BIT(type) (1 << (type))

/* the vsync_count past which kmFlipFrameBuffer's second wait for flip_pending
 * ends in kmiFatalErrorEntry(KMI_FATAL_FLIP_TIMEOUT) */
#define FLIP_RETRY_TIMEOUT 20

/* a skip for kmiReqRestOfDMA that is no ListType, so that it sends every
 * list */
#define NO_LIST 0xff

/* byte cursors at one slot's entries in list_start and list_size. each is
 * DEVICE_BYTES, kmiDeviceExtension's start, plus the entry's offset in it.
 * START_CURSOR and SIZE_CURSOR give the cursor at list 0's entry. START_AT and
 * SIZE_AT give the entry a cursor is at. a row's size moves a cursor to the
 * next list's entry. the step past the last list leaves a cursor beyond
 * list_start or list_size, but still inside the record */
#define DEVICE_BYTES ((volatile unsigned char *)&kmiDeviceExtension)
#define START_CURSOR(slot)                                                     \
    (DEVICE_BYTES +                                                            \
     ((volatile unsigned char *)kmiDeviceExtension.list_start.row -            \
      DEVICE_BYTES) +                                                          \
     ((slot) * sizeof(PKMDWORD)))
#define SIZE_CURSOR(slot)                                                      \
    (DEVICE_BYTES +                                                            \
     ((volatile unsigned char *)kmiDeviceExtension.list_size - DEVICE_BYTES) + \
     ((slot) * sizeof(KMDWORD)))
#define START_AT(cursor) (*(PKMDWORD *)(cursor))
#define SIZE_AT(cursor) (*(KMDWORD *)(cursor))

/* list_start's and list_size's rows as records, a member for each list in
 * ListType order */
struct start_rows {
    PKMDWORD opaque[KMI_SLOTS];
    PKMDWORD opaque_modifier[KMI_SLOTS];
    PKMDWORD translucent[KMI_SLOTS];
    PKMDWORD translucent_modifier[KMI_SLOTS];
    PKMDWORD punchthrough[KMI_SLOTS];
};
struct size_rows {
    KMDWORD opaque[KMI_SLOTS];
    KMDWORD opaque_modifier[KMI_SLOTS];
    KMDWORD translucent[KMI_SLOTS];
    KMDWORD translucent_modifier[KMI_SLOTS];
    KMDWORD punchthrough[KMI_SLOTS];
};
#define STARTS (*(volatile struct start_rows *)&kmiDeviceExtension.list_start)
#define SIZES (*(volatile struct size_rows *)&kmiDeviceExtension.list_size)

/* kmiVertexBuff's list bases, the current bank's, as a record */
#define LIST_BASES ((struct kmi_list_bases *)kmiVertexBuff)

/* the frame buffer write registers of a render into a texture */
struct render_target {
    KMDWORD control;
    KMDWORD stride;
    KMDWORD address;
    KMDWORD clip_x;
    KMDWORD clip_y;
    /* 4 bytes no code reads or writes. they bring kmiTextureRenderParam,
     * this file's bss, to the 24 bytes the image gives it */
    KMDWORD unk_14;
};

/* 4 bytes no code reads or writes */
static KMBYTE dat_8c67f388[4] = {0};
/* the vertex buffer bank, 0 or 1, that this file passes kmiFlipVertexBuffer.
 * kmRender moves it to the other bank before its call, and no other call
 * changes it. kmSetFramebufferTexture also indexes fb_start with it */
static KMDWORD vertex_bank = 0;
/* set by kmRenderDirect, and cleared by kmRender and by a kmRenderTexture
 * that succeeds. while it is set, kmFlipFrameBuffer sends no lists, and gives
 * the tile accelerator the new write slot */
static KMINT32 render_direct = 0;

/* the end-of-list control word. kmRender writes it after each list it ends,
 * and kmFlipFrameBuffer sends it after a NOBUF model's list */
static const KMDWORD list_end = 0x00000000;
/* a word no code reads */
static const KMDWORD dat_8c678cac = 0x40000000;
/* the polygon header kmRender writes at the start of each list it cuts back.
 * under a NOBUF model, kmRender also sends it to the tile accelerator when
 * vertex_buffer_list's list is empty. kmRender sets the list's type in a
 * copy's control word */
static const struct list_header empty_header = {
    0x80000000,
    0x00000000,
    0x00800400,
    0x00000000,
    {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff},
};

#ifdef NONMATCHING
#define DUMMY_DEPTH {1.00000002e-10F}
#else
#define DUMMY_DEPTH 1.00000002e-10F
#endif

/* the opaque triangle kmiSetOpaqueDummy writes into the opaque list. it
 * reaches from the origin to 2048 pixels along each axis */
/* NOLINTBEGIN(clang-diagnostic-missing-braces) */
struct dummy_polygon kmiDummyOpaque = {
    {0x80040012,
     0x00800000,
     0x20800000,
     0x00000000,
     {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}},
    {
        {KM_VERTEXPARAM_NORMAL, 0.0F, 0.0F, DUMMY_DEPTH, 1.0F, 1.0F, 0.0F,
         0.0F},
        {KM_VERTEXPARAM_NORMAL, 2048.0F, 0.0F, DUMMY_DEPTH, 1.0F, 0.0F, 1.0F,
         0.0F},
        {KM_VERTEXPARAM_ENDOFSTRIP, 0.0F, 2048.0F, DUMMY_DEPTH, 1.0F, 0.0F,
         0.0F, 1.0F},
    },
};
/* NOLINTEND(clang-diagnostic-missing-braces) */
#undef DUMMY_DEPTH

struct render_target kmiTextureRenderParam;

/* write kmiDummyOpaque at the opaque list's write pointer, through the store
 * queues, and move the pointer past it */
void kmiSetOpaqueDummy(void)
{
    KMDWORD address = (KMDWORD)kmiCurrentVertexBuff[KM_OPAQUE_POLYGON];
    register unsigned char *block = (unsigned char *)&kmiDummyOpaque;
    KMDWORD queue;
    int n;

    QACR0 = QACR_AREA(address);
    QACR1 = QACR_AREA(address);
    queue = (address & SQ_OFFSET) | SQ_BASE;
    for (n = 0; n < (int)(sizeof(kmiDummyOpaque) / SQ_BYTES); n++) {
        kmiMemCopy8((PKMDWORD)queue, (PKMDWORD)block, SQ_BYTES);
        prefetch((void *)queue);
        queue += SQ_BYTES;
        block += SQ_BYTES;
    }
    kmiCurrentVertexBuff[KM_OPAQUE_POLYGON] += sizeof(kmiDummyOpaque) / 4;
}

KMSTATUS kmActivateFrameBuffer(PKMSURFACEDESC pPrimarySurfaceDesc,
                               PKMSURFACEDESC pBackBufferSurfaceDesc,
                               KMBOOLEAN fStripBuffer, KMBOOLEAN fWaitVSync)
{
    PKMSURFACEDESC front;
    PKMSURFACEDESC back;
    KMBOOLEAN strip;
    KMDWORD zero;
    KMSTATUS status;

    back = pBackBufferSurfaceDesc;
    strip = fStripBuffer;
    front = pPrimarySurfaceDesc;
    status = zero = 0;
    if (0) {
        front = pPrimarySurfaceDesc;
    }
    if (front == NULL || back == NULL) {
        return KMSTATUS_INVALID_SURFACE;
    }
    kmiSystemConfig.front = front;
    kmiSystemConfig.back = back;
    kmiSystemConfig.wait_vsync = fWaitVSync;
    kmiSystemConfig.strip_buffer = strip;
    kmiDeviceExtension.strip_buffer = strip;
    if (kmiGetSysConfigFlag() == KMI_CONFIGURED) {
        if (front->fSurfaceFlags != back->fSurfaceFlags) {
            return KMSTATUS_INVALID_SURFACE_TYPE;
        }
        if (front->uSize.dwFrameBufferSize != back->uSize.dwFrameBufferSize) {
            return KMSTATUS_INVALID_SURFACE_SIZE;
        }
        kmiDeviceExtension.fb_start[0] = (KMDWORD)front->pSurface;
        kmiDeviceExtension.unk_334[0] = 0;
        kmiDeviceExtension.fb_start[1] = (KMDWORD)back->pSurface;
        kmiDeviceExtension.unk_334[1] = 0;
        kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
        kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start1);
        kmiWriteRegister(FB_WRITE_START1, kmiDeviceExtension.fb_start[0]);
        kmiWriteRegister(FB_WRITE_START2, kmiDeviceExtension.fb_start[1]);
        kmiDeviceExtension.fb_read_start1 = kmiDeviceExtension.fb_start[0];
        kmiDeviceExtension.fb_read_start2 = kmiDeviceExtension.fb_start[1];
        if (strip == TRUE) {
            *(volatile KMDWORD *)&kmiDeviceExtension.field_offset[0] = zero;
            *(volatile KMDWORD *)&kmiDeviceExtension.field_offset[1] = zero;
            kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
            kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start2);
        } else {
            kmiWriteRegister(FB_READ_START1, kmiDeviceExtension.fb_read_start1);
            kmiWriteRegister(FB_READ_START2, kmiDeviceExtension.fb_read_start1);
        }
        kmiDeviceExtension.display_changed = TRUE;
        kmiDeviceExtension.wait_vsync = fWaitVSync;
    } else if (kmiAddSysConfigFlag(KMI_CONFIG_ACTIVATE) == KMI_CONFIG_ALL) {
        kmiSetSysConfigFlag(KMI_CONFIGURED);
        status = kmiAllocSysConfig(kmiSystemConfig.buffer_mode);
    }
    return status;
}

/* queue each list of the write slot whose size isn't 0 for DMA to the tile
 * accelerator. each goes with its end-of-list parameter. list skip is never
 * sent. while common_modifier is TRUE, the common modifier buffer goes ahead of
 * each modifier list. the buffer's first word takes that list's type. a request
 * the full DMA queue refuses is made again until the queue takes it */
void kmiReqRestOfDMA(KMDWORD skip)
{
    KMDWORD *handle;
    KMDWORD slot = kmiDeviceExtension.write_slot;
    volatile unsigned char *start;
    volatile unsigned char *size;
    KMDWORD list;

    start = START_CURSOR(slot);
    size = SIZE_CURSOR(slot);
    for (list = 0; list < KMI_LISTS; list++) {
        if (SIZE_AT(size) != 0 && skip != list) {
            if (kmiDeviceExtension.common_modifier == TRUE &&
                (list == KM_OPAQUE_MODIFIER || list == KM_TRANS_MODIFIER)) {
                *kmiDeviceExtension.common_modifier_data =
                    (*kmiDeviceExtension.common_modifier_data &
                     ~LIST_TYPE_MASK) |
                    LIST_TYPE(list);
                while (kmiDMAtoTARequest(
                           TA_INPUT, kmiDeviceExtension.common_modifier_data,
                           kmiDeviceExtension.common_modifier_size,
                           DMA_SOURCE_UP, &handle) == DMA_QUEUE_FULL) {
                }
            }
            while (kmiDMAtoTARequest(TA_INPUT, START_AT(start),
                                     SIZE_AT(size) + END_OF_LIST, DMA_SOURCE_UP,
                                     &handle) == DMA_QUEUE_FULL) {
            }
        }
        size += sizeof kmiDeviceExtension.list_size[0];
        start += sizeof kmiDeviceExtension.list_start.row[0];
    }
}

KMSTATUS kmFlipFrameBuffer(void)
{
    KMDWORD *handle;
    volatile unsigned char *start;
    volatile unsigned char *size;
    KMDWORD slot;
    int timeout;
    KMDWORD bank;

    if (render_direct == 0) {
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
            kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
                SLOT_READY;
            kmiDeviceExtension.flip_pending = 1;
        } else {
            kmiIntStatisticData.ta_start = TCNT0;
            slot = kmiDeviceExtension.write_slot;
            kmiDeviceExtension.ta_slot = slot;
            kmiDeviceExtension.ta_busy = 1;
            kmiDeviceExtension.lists_done = 0;
            kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
            kmiDeviceExtension.flip_pending = 1;
            kmiIntStatisticData.ta_wait = 0;
            kmiDeviceExtension.slot_state[slot] = SLOT_IN_TA;
            if (kmiDeviceExtension.vertex_buffer_model & NOBUF) {
                QACR0 = QACR_AREA(TA_INPUT);
                QACR1 = QACR_AREA(TA_INPUT);
                kmiMemCopy4((void *)SQ_BASE, (void *)&list_end, 4);
                prefetch((void *)SQ_BASE);
                kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
            } else {
                start = START_CURSOR(kmiDeviceExtension.write_slot);
                size = SIZE_CURSOR(kmiDeviceExtension.write_slot);
                size += kmiDeviceExtension.vertex_buffer_list *
                        sizeof kmiDeviceExtension.list_size[0];
                start += kmiDeviceExtension.vertex_buffer_list *
                         sizeof kmiDeviceExtension.list_start.row[0];
                while (kmiDMAtoTARequest(TA_INPUT, START_AT(start),
                                         SIZE_AT(size) + END_OF_LIST,
                                         DMA_SOURCE_UP,
                                         &handle) == DMA_QUEUE_FULL) {
                }
                kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
            }
        }
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.flip_pending != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            kmiDeviceExtension.vertex_timeout +
                kmiDeviceExtension.render_timeout + 1) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiDeviceExtension.vsync_count = kmiDeviceExtension.render_busy = 0;
        timeout = 0;
        if (kmiDeviceExtension.flip_pending != 0) {
            do {
                RUN_WAIT_VSYNC();
                if (kmiDeviceExtension.vsync_count > FLIP_RETRY_TIMEOUT) {
                    timeout = 1;
                    break;
                }
            } while (kmiDeviceExtension.flip_pending != 0);
        }
        if (timeout) {
            kmiFatalErrorEntry(KMI_FATAL_FLIP_TIMEOUT);
        }
    }
    kmiDeviceExtension.write_slot++;
    kmiDeviceExtension.write_slot &= KMI_SLOTS - 1;
    kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] = SLOT_FILLING;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V ||
        render_direct == 1) {
        bank = kmiDeviceExtension.write_slot & 1;
        kmiWriteRegister(SOFT_RESET, RESET_TA);
        kmiWriteRegister(SOFT_RESET, 0);
        kmiWriteRegister(TA_OL_BASE, kmiDeviceExtension.ta_bank[bank].ol_base);
        kmiWriteRegister(TA_OL_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].ol_limit);
        kmiWriteRegister(TA_ISP_BASE,
                         kmiDeviceExtension.ta_bank[bank].isp_base);
        kmiWriteRegister(TA_ISP_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].isp_limit);
        kmiWriteRegister(TA_NEXT_OPB_INIT,
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);
        kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
        kmiReadRegister(TA_LIST_INIT);
        kmiDeviceExtension.lists_done = 0;
        kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
        if (render_direct != 0) {
            kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
            kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
                SLOT_IN_TA;
            kmiDeviceExtension.ta_busy = 1;
            kmiDeviceExtension.slots_held = 1;
        }
    }
    return KMSTATUS_SUCCESS;
}

/* render ta_slot's bank of the tile accelerator into the frame buffer target
 * describes. the call sets render_busy, and under KMI_CAP_RESET_BEFORE_RENDER
 * resets the renderer. it points the renderer at the bank, and the frame buffer
 * write registers at target. the render starts once the tile accelerator is
 * idle.
 *
 * a tile accelerator still busy once vsync_count passes vertex_timeout ends
 * the call without a render. the call then writes kmiDeviceExtension's values
 * back to the write control, stride and clip registers. FB_WRITE_START1 keeps
 * target's address. the call clears ta_busy and texture_render, and
 * kmiFlipVertexBuffer starts the lists over */
/* @bug that timeout leaves render_busy set, with no render to clear it. while
 * it stays set, the interrupt handler starts no render and moves no slot */
void kmiStartRenderTextureEntry(struct render_target *target)
{
    KMINT32 bank;
    KMINT32 offset;
    int timeout;

    kmiDeviceExtension.render_busy = 1;
    bank = kmiDeviceExtension.ta_slot & 1;
    if (kmiDeviceExtension.capabilities & KMI_CAP_RESET_BEFORE_RENDER) {
        kmiWriteRegister(SOFT_RESET, RESET_RENDERER);
        kmiWriteRegister(SOFT_RESET, 0);
    }
    offset = bank;
    kmiWriteRegister(REGION_BASE,
                     kmiDeviceExtension.ta_bank[offset].region_base);
    kmiWriteRegister(PARAM_BASE, kmiDeviceExtension.ta_bank[offset].isp_base);
    kmiWriteRegister(FB_WRITE_START1, target->address);
    kmiWriteRegister(FB_WRITE_CONTROL, target->control);
    kmiWriteRegister(FB_WRITE_STRIDE, target->stride);
    kmiWriteRegister(FB_CLIP_X, target->clip_x);
    kmiWriteRegister(FB_CLIP_Y, target->clip_y);
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.ta_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.vertex_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiWriteRegister(FB_WRITE_CONTROL, kmiDeviceExtension.fb_write_control);
        kmiWriteRegister(FB_WRITE_STRIDE, kmiDeviceExtension.fb_write_stride);
        kmiWriteRegister(FB_CLIP_X, kmiDeviceExtension.fb_clip_x);
        kmiWriteRegister(FB_CLIP_Y, kmiDeviceExtension.fb_clip_y);
        kmiDeviceExtension.ta_busy = 0;
        kmiDeviceExtension.texture_render = 0;
        kmiFlipVertexBuffer(vertex_bank);
        return;
    }
    kmiWriteRegister(BACKGROUND_TAG, kmiDeviceExtension.background_tag);
    kmiWriteRegister(BACKGROUND_DEPTH,
                     kmiDeviceExtension.background_depth & ~15);
    kmiWriteRegister(START_RENDER, 0xffffffff);
}

/* set kmiTextureRenderParam.control to fb_write_control, with FB_PACK taken
 * from surface's format. for a twiddled surface, or one whose BitDepth isn't
 * KMI_BITDEPTH_16, it sets nothing and returns KMSTATUS_INVALID_TEXTURE_TYPE.
 * otherwise it returns KMSTATUS_SUCCESS */
static KMSTATUS set_texture_render_format(PKMSURFACEDESC surface)
{
    if ((surface->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) ||
        surface->BitDepth != KMI_BITDEPTH_16) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    /* for the three formats below, surface goes on to hold the pack mode */
    switch (surface->PixelFormat & TEX_FORMAT) {
    case KM_PIXELFORMAT_ARGB1555:
        surface = (PKMSURFACEDESC)FB_PACK_ARGB1555;
        break;
    case KM_PIXELFORMAT_RGB565:
        surface = (PKMSURFACEDESC)FB_PACK_RGB565;
        break;
    case KM_PIXELFORMAT_ARGB4444:
        surface = (PKMSURFACEDESC)FB_PACK_ARGB4444;
        break;
    }
    /* @bug any other format leaves surface holding the descriptor's address,
     * and control takes every bit the address sets */
    kmiTextureRenderParam.control =
        (kmiDeviceExtension.fb_write_control & ~FB_PACK) | (KMDWORD)surface;
    return KMSTATUS_SUCCESS;
}

void kmiInitRenderer(void)
{
}

/* record list's size in bytes, and end it with an end-of-list parameter,
 * whose control word alone is written */
#define CLOSE_LIST(list)                                                       \
    {                                                                          \
        *size[list] = (kmiCurrentVertexBuff[list] - *start[list]) * 4;         \
        kmiMemCopy4(kmiCurrentVertexBuff[list], (void *)&list_end, 4);         \
        kmiCurrentVertexBuff[list] += END_OF_LIST / 4;                         \
    }
#define UPDATE_LIST_MAX(list)                                                  \
    if (*size[list] > kmiIntStatisticData.list_max[list]) {                    \
        kmiIntStatisticData.list_max[list] = *size[list];                      \
    }
/* leave only the header and the end-of-list word in list */
#define EMPTY_LIST(list)                                                       \
    {                                                                          \
        kmiMemCopy4(*start[list], &header, sizeof(header));                    \
        kmiMemCopy4(*start[list] + (sizeof(header) / 4), (void *)&list_end,    \
                    4);                                                        \
        *size[list] = sizeof(header);                                          \
    }

KMSTATUS kmRender(void)
{
    PKMDWORD *start[KMI_LISTS];
    KMDWORD *size[KMI_LISTS];
    struct list_header header;
    KMDWORD *control;
    KMDWORD *queue;
    register KMDWORD slot;
    PKMDWORD **opaque;
    PKMDWORD **translucent_modifier;
    int i;
    int j;

    (void)start;
    header = empty_header;
    if ((kmiDeviceExtension.capabilities & KMI_CAP_DUMMY_OPAQUE) &&
        kmiDeviceExtension.opaque_opb && kmiDeviceExtension.translucent_opb &&
        kmiDeviceExtension.presort) {
        kmiSetOpaqueDummy();
    }
    slot = kmiDeviceExtension.write_slot;
    start[KM_OPAQUE_POLYGON] = (PKMDWORD *)&STARTS.opaque[slot];
    opaque = &start[KM_OPAQUE_POLYGON];
    start[KM_OPAQUE_MODIFIER] = (PKMDWORD *)&STARTS.opaque_modifier[slot];
    start[KM_TRANS_POLYGON] = (PKMDWORD *)&STARTS.translucent[slot];
    start[KM_TRANS_MODIFIER] = (PKMDWORD *)&STARTS.translucent_modifier[slot];
    start[KM_PUNCHTHROUGH_POLYGON] = (PKMDWORD *)&STARTS.punchthrough[slot];
    size[KM_OPAQUE_POLYGON] = (KMDWORD *)&SIZES.opaque[slot];
    size[KM_OPAQUE_MODIFIER] = (KMDWORD *)&SIZES.opaque_modifier[slot];
    size[KM_TRANS_POLYGON] = (KMDWORD *)&SIZES.translucent[slot];
    size[KM_TRANS_MODIFIER] = (KMDWORD *)&SIZES.translucent_modifier[slot];
    size[KM_PUNCHTHROUGH_POLYGON] = (KMDWORD *)&SIZES.punchthrough[slot];
    **opaque = LIST_BASES->opaque;
    *start[KM_OPAQUE_MODIFIER] = LIST_BASES->opaque_modifier;
    translucent_modifier = &start[KM_TRANS_MODIFIER];
    *start[KM_TRANS_POLYGON] = LIST_BASES->translucent;
    **translucent_modifier = LIST_BASES->translucent_modifier;
    *start[KM_PUNCHTHROUGH_POLYGON] = LIST_BASES->punchthrough;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        for (i = 0; i < KMI_LISTS; i++) {
            if (LIST_BIT(i) & kmiDeviceExtension.lists_used) {
                CLOSE_LIST(i);
            }
        }
        for (i = 0; i < KMI_LISTS; i++) {
            if (!(LIST_BIT(i) & kmiDeviceExtension.lists_used)) {
                *size[i] = 0;
            }
        }
        for (i = 0, control = &header.control; i < KMI_LISTS; i++) {
            if (LIST_BIT(i) & kmiDeviceExtension.lists_used) {
                UPDATE_LIST_MAX(i);
                if (*size[i] > kmiDeviceExtension.list_limit[i]) {
                    for (j = 0; j < KMI_LISTS; j++) {
                        if (LIST_BIT(j) & kmiDeviceExtension.lists_used) {
                            *control =
                                (*control & ~LIST_TYPE_MASK) | LIST_TYPE(j);
                            if (0) {
                                header.control = ~LIST_TYPE_MASK;
                            }
                            EMPTY_LIST(j);
                        }
                    }
                    kmiFatalErrorEntry(KMI_FATAL_LIST_LIMIT);
                    break;
                }
            }
        }
    } else if (kmiDeviceExtension.vertex_buffer_model & NOBUF) {
        for (i = 0, control = &header.control; i < KMI_LISTS; i++) {
            if ((KMDWORD)i != kmiDeviceExtension.vertex_buffer_list) {
                if (LIST_BIT(i) & kmiDeviceExtension.lists_used) {
                    CLOSE_LIST(i);
                    UPDATE_LIST_MAX(i);
                    if (*size[i] > kmiDeviceExtension.list_limit[i]) {
                        for (j = 0; j < KMI_LISTS; j++) {
                            if ((KMDWORD)j !=
                                    kmiDeviceExtension.vertex_buffer_list &&
                                (LIST_BIT(j) & kmiDeviceExtension.lists_used)) {
                                *control =
                                    (*control & ~LIST_TYPE_MASK) | LIST_TYPE(j);
                                EMPTY_LIST(j);
                            } else {
                                *size[j] = 0;
                            }
                        }
                        kmiFatalErrorEntry(KMI_FATAL_LIST_LIMIT);
                        break;
                    }
                } else {
                    *size[i] = 0;
                }
            }
        }
        if (kmiCurrentVertexBuff[kmiDeviceExtension.vertex_buffer_list] ==
            *start[kmiDeviceExtension.vertex_buffer_list]) {
            QACR0 = QACR_AREA(TA_INPUT);
            QACR1 = QACR_AREA(TA_INPUT);
            control = &header.control;
            *control = (*control & ~LIST_TYPE_MASK) |
                       LIST_TYPE(kmiDeviceExtension.vertex_buffer_list &
                                 LIST_TYPE_BITS);
            queue = (KMDWORD *)(((KMDWORD)kmiCurrentVertexBuff
                                     [kmiDeviceExtension.vertex_buffer_list] &
                                 SQ_OFFSET) |
                                SQ_BASE);
            kmiMemCopy4(queue, &header, sizeof(header));
            prefetch(queue);
        }
    } else {
        kmQueryFinishFlushVertexBuffer();
        for (i = 0, control = &header.control; i < KMI_LISTS; i++) {
            CLOSE_LIST(i);
            if (!(LIST_BIT(i) & kmiDeviceExtension.lists_used)) {
                *size[i] = 0;
            }
            if (LIST_BIT(i) & kmiDeviceExtension.lists_used) {
                UPDATE_LIST_MAX(i);
                if (*size[i] > kmiDeviceExtension.list_limit[i]) {
                    for (j = 0; j < KMI_LISTS; j++) {
                        if (LIST_BIT(j) & kmiDeviceExtension.lists_used) {
                            *control =
                                (*control & ~LIST_TYPE_MASK) | LIST_TYPE(j);
                            EMPTY_LIST(j);
                        } else {
                            *size[j] = 0;
                        }
                    }
                    kmiFatalErrorEntry(KMI_FATAL_LIST_LIMIT);
                    break;
                }
            }
        }
    }
    render_direct = 0;
    vertex_bank = (vertex_bank + 1) & 1;
    kmiFlipVertexBuffer(vertex_bank);
    return KMSTATUS_SUCCESS;
}

/* set flip_pending and render_direct, and clear slots_held. the next
 * kmFlipFrameBuffer then sends no lists, and hands the tile accelerator the new
 * write slot. kmRenderDirect returns render_direct's address, not a status. no
 * header declares kmRenderDirect, and nothing calls it */
KMSTATUS kmRenderDirect(void)
{
    kmiDeviceExtension.flip_pending = 1;
    kmiDeviceExtension.slots_held = 0;
    render_direct = 1;
    return (KMSTATUS)&render_direct;
}

/* the end-of-list control word, as list_end, for kmRenderTexture.
 * kmRenderTexture writes it after each list it ends, and under
 * KM_LATENCYMODEL_2V sends it after vertex_buffer_list's list */
static const KMDWORD texture_list_end = 0x00000000;

#ifdef KAMUI_111
/* the polygon header, as empty_header, for KAMUI_111's kmRenderTexture */
static const struct list_header texture_header = {
    0x80000000,
    0x00000000,
    0x00800400,
    0x00000000,
    {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff},
};
#endif

KMSTATUS kmRenderTexture(PKMSURFACEDESC pTextureSurface)
{
    /* 32 bytes of kmRenderTexture's stack frame that no code reads or writes.
     * the frame holds them under either release */
    KMBYTE reserved[32];
#ifdef KAMUI_111
    KMDWORD *control;
    struct list_header header;
    KMDWORD address;
#endif
    KMDWORD saved_clip_y;
    KMDWORD saved_clip_x;
    KMDWORD saved_tag;
    KMDWORD *queue;
    register KMDWORD slot;
    KMDWORD bank;
    volatile unsigned char *start;
    volatile unsigned char *size;
    KMUINT32 list;
    KMSTATUS status;
    int timeout;
    KMDWORD value;
    KMDWORD stack;

#ifdef KAMUI_111
    /* under KM_LATENCYMODEL_2V, KAMUI_111 first sends the tile accelerator a
     * header of vertex_buffer_list's type, through the store queues. the
     * end-of-list word sent below closes that list */
    address = (KMDWORD)&header;
    header = texture_header;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        QACR0 = QACR_AREA(TA_INPUT);
        QACR1 = QACR_AREA(TA_INPUT);
        control = (KMDWORD *)address;
        *control =
            (*control & ~LIST_TYPE_MASK) |
            LIST_TYPE(kmiDeviceExtension.vertex_buffer_list & LIST_TYPE_BITS);
        queue = (KMDWORD *)(((KMDWORD)kmiCurrentVertexBuff
                                 [kmiDeviceExtension.vertex_buffer_list] &
                             SQ_OFFSET) |
                            SQ_BASE);
        kmiMemCopy4(queue, (void *)address, sizeof(header));
        prefetch(queue);
    }
#endif
    status = set_texture_render_format(pTextureSurface);
    if (status != KMSTATUS_SUCCESS) {
        kmiFlipVertexBuffer(vertex_bank);
        return status;
    }
    /* a stride surface takes the width kmSetStrideWidth set for every stride
     * texture */
    if (pTextureSurface->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) {
        kmiTextureRenderParam.stride = WRITE_STRIDE(
            (kmiReadRegister(TEXTURE_CONTROL) & STRIDE) << STRIDE_SHIFT);
    } else {
        kmiTextureRenderParam.stride = WRITE_STRIDE(pTextureSurface->u0.Width);
    }
    kmiTextureRenderParam.address =
        (KMDWORD)pTextureSurface->pSurface | FB_WRITE_TEXTURE;
    slot = kmiDeviceExtension.write_slot;
    bank = slot & 1;
    start = START_CURSOR(slot);
    size = SIZE_CURSOR(slot);
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiDeviceExtension.vsync_count = 0;
        timeout = 0;
        while (kmiDeviceExtension.ta_busy != 0) {
            RUN_WAIT_VSYNC();
            if (kmiDeviceExtension.vsync_count >
                *(&kmiDeviceExtension.vertex_timeout)) {
                timeout = 1;
                break;
            }
        }
        if (timeout) {
            kmiDeviceExtension.texture_render = 0;
            kmiDeviceExtension.ta_busy = 0;
            kmiFlipVertexBuffer(vertex_bank);
            return (KMSTATUS)-1;
        }
    }
    STARTS.opaque[slot] = kmiVertexBuff[KM_OPAQUE_POLYGON];
    STARTS.opaque_modifier[slot] = kmiVertexBuff[KM_OPAQUE_MODIFIER];
    STARTS.translucent[slot] = kmiVertexBuff[KM_TRANS_POLYGON];
    STARTS.translucent_modifier[slot] = kmiVertexBuff[KM_TRANS_MODIFIER];
    STARTS.punchthrough[slot] = kmiVertexBuff[KM_PUNCHTHROUGH_POLYGON];
    for (list = 0; list < KMI_LISTS; list++) {
        SIZE_AT(size) = (kmiCurrentVertexBuff[list] - START_AT(start)) * 4;
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            list != kmiDeviceExtension.vertex_buffer_list) {
            if (LIST_BIT(list) & kmiDeviceExtension.lists_used) {
                kmiMemCopy4(kmiCurrentVertexBuff[list],
                            (void *)&texture_list_end, 4);
                kmiCurrentVertexBuff[list] += END_OF_LIST / 4;
                if (SIZE_AT(size) > kmiDeviceExtension.list_limit[list]) {
                    kmiFatalErrorEntry(KMI_FATAL_LIST_LIMIT);
                }
            }
        }
        size += sizeof kmiDeviceExtension.list_size[0];
        start += sizeof kmiDeviceExtension.list_start.row[0];
    }
    saved_tag = kmiDeviceExtension.background_tag;
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.render_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.render_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiDeviceExtension.ta_busy = 0;
        kmiFlipVertexBuffer(vertex_bank);
        return (KMSTATUS)-1;
    }
    kmiDeviceExtension.texture_render = 1;
    kmiDeviceExtension.ta_busy = 1;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiWriteRegister(SOFT_RESET, RESET_TA);
        kmiWriteRegister(SOFT_RESET, 0);
        value = kmiDeviceExtension.ta_bank[bank].ol_base;
        kmiWriteRegister(TA_OL_BASE, value);
        value = kmiDeviceExtension.ta_bank[bank].ol_limit;
        kmiWriteRegister(TA_OL_LIMIT, value);
        value = kmiDeviceExtension.ta_bank[bank].isp_base;
        kmiWriteRegister(TA_ISP_BASE, value);
        kmiWriteRegister(TA_ISP_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].isp_limit);
        kmiWriteRegister(TA_NEXT_OPB_INIT,
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);
        kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
        kmiReadRegister(TA_LIST_INIT);
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.render_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.render_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiDeviceExtension.texture_render = 0;
        kmiFlipVertexBuffer(vertex_bank);
        return (KMSTATUS)-2;
    }
    kmiDeviceExtension.ta_slot = slot;
    kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    kmiDeviceExtension.lists_done = 0;
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiReqRestOfDMA(NO_LIST);
    } else {
        QACR0 = QACR_AREA(TA_INPUT);
        QACR1 = QACR_AREA(TA_INPUT);
        queue = (KMDWORD *)(((KMDWORD)kmiCurrentVertexBuff
                                 [kmiDeviceExtension.vertex_buffer_list] &
                             SQ_OFFSET) |
                            SQ_BASE);
        kmiMemCopy4(queue, (void *)&texture_list_end, 4);
        prefetch(queue);
        kmiReqRestOfDMA(kmiDeviceExtension.vertex_buffer_list);
    }
    saved_clip_x = kmiDeviceExtension.fb_clip_x;
    saved_clip_y = kmiDeviceExtension.fb_clip_y;
    kmSetPixelClipping(
        0, 0,
        pTextureSurface->u0.Width > kmiDeviceExtension.display_width
            ? kmiDeviceExtension.display_width
            : pTextureSurface->u0.Width - 1,
        pTextureSurface->u1.Height > kmiDeviceExtension.display_height
            ? kmiDeviceExtension.display_height
            : pTextureSurface->u1.Height - 1);
    kmiTextureRenderParam.clip_x = kmiDeviceExtension.fb_clip_x;
    kmiTextureRenderParam.clip_y = kmiDeviceExtension.fb_clip_y;
    kmiDeviceExtension.fb_clip_x = saved_clip_x;
    kmiDeviceExtension.fb_clip_y = saved_clip_y;
    kmiStartRenderTextureEntry(&kmiTextureRenderParam);
    kmiDeviceExtension.background_tag = saved_tag;
    kmiFlipVertexBuffer(vertex_bank);
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        kmiDeviceExtension.vsync_count = 0;
        timeout = 0;
        while (kmiDeviceExtension.render_busy != 0) {
            RUN_WAIT_VSYNC();
            if (kmiDeviceExtension.vsync_count >
                *(&kmiDeviceExtension.render_timeout)) {
                timeout = 1;
                break;
            }
        }
        if (timeout) {
            kmiDeviceExtension.texture_render = 0;
            return (KMSTATUS)-3;
        }
        kmiWriteRegister(SOFT_RESET, RESET_TA);
        kmiWriteRegister(SOFT_RESET, 0);
        kmiWriteRegister(TA_OL_BASE, kmiDeviceExtension.ta_bank[bank].ol_base);
        kmiWriteRegister(TA_OL_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].ol_limit);
        kmiWriteRegister(TA_ISP_BASE,
                         kmiDeviceExtension.ta_bank[bank].isp_base);
        kmiWriteRegister(TA_ISP_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].isp_limit);
        kmiWriteRegister(TA_NEXT_OPB_INIT,
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);
        kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
        kmiReadRegister(TA_LIST_INIT);
    }
    render_direct = 0;
#ifdef NONMATCHING
#ifdef DREAMCAST
    stack = (KMDWORD)__builtin_stack_address();
#else
    stack = (KMDWORD)__builtin_frame_address(0);
#endif
#else
    /* the image stores R15, the stack pointer, in stack_pointer. this arm
     * stores stack, which nothing sets */
#endif
    /* NOLINTNEXTLINE(clang-diagnostic-uninitialized) */
    kmiDeviceExtension.stack_pointer = stack;
    return KMSTATUS_SUCCESS;
}

/* render ta_slot's bank of the tile accelerator into surface, which must be one
 * kmRenderTexture takes. for a surface kmRenderTexture refuses,
 * kmRenderTextureDirect returns KMSTATUS_INVALID_TEXTURE_TYPE, and
 * kmiFlipVertexBuffer starts the lists over. the write stride comes from
 * surface's Width, even for a stride surface. the render clips to the smaller
 * of each of surface's sides and the display's.
 *
 * the call makes three waits, and one that runs out ends the call. the tile
 * accelerator's wait counts against vertex_timeout, and leaves every flag as it
 * was when it runs out. the renderer's wait counts against render_timeout, and
 * clears render_busy when it runs out. the call then renders with
 * texture_render set. the render's wait counts against render_timeout, and
 * clears texture_render when it runs out.
 *
 * after the render, the call resets the tile accelerator for the write slot's
 * bank. it hands the tile accelerator the write slot, as kmFlipFrameBuffer does
 * after kmRenderDirect. it returns KMSTATUS_SUCCESS */
/* @bug when a wait runs out, kmRenderTextureDirect returns no status. the
 * caller gets what R0 still holds, the address of the limit the wait read. the
 * port returns that address */
KMSTATUS kmRenderTextureDirect(PKMSURFACEDESC surface)
{
    KMDWORD saved_clip_y;
    KMDWORD saved_clip_x;
    register KMDWORD slot;
    KMSTATUS status;
    int timeout;

    status = set_texture_render_format(surface);
    if (status != KMSTATUS_SUCCESS) {
        kmiFlipVertexBuffer(vertex_bank);
        return status;
    }
    kmiTextureRenderParam.stride = WRITE_STRIDE(surface->u0.Width);
    kmiTextureRenderParam.address =
        (KMDWORD)surface->pSurface | FB_WRITE_TEXTURE;
    slot = kmiDeviceExtension.write_slot;
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.ta_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.vertex_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
#ifdef NONMATCHING
        return (KMSTATUS)&kmiDeviceExtension.vertex_timeout;
#else
        /* R0 still holds &vertex_timeout */
        return; /* NOLINT(clang-diagnostic-return-mismatch) */
#endif
    }
    kmiDeviceExtension.vsync_count = 0;
    timeout = 0;
    while (kmiDeviceExtension.render_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.render_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiDeviceExtension.render_busy = 0;
#ifdef NONMATCHING
        return (KMSTATUS)&kmiDeviceExtension.render_timeout;
#else
        /* R0 still holds &render_timeout */
        return; /* NOLINT(clang-diagnostic-return-mismatch) */
#endif
    }
    kmiDeviceExtension.texture_render = 1;
    saved_clip_x = kmiDeviceExtension.fb_clip_x;
    saved_clip_y = kmiDeviceExtension.fb_clip_y;
    kmSetPixelClipping(0, 0,
                       surface->u0.Width > kmiDeviceExtension.display_width
                           ? kmiDeviceExtension.display_width
                           : surface->u0.Width,
                       surface->u1.Height > kmiDeviceExtension.display_height
                           ? kmiDeviceExtension.display_height
                           : surface->u1.Height);
    kmiTextureRenderParam.clip_x = kmiDeviceExtension.fb_clip_x;
    kmiTextureRenderParam.clip_y = kmiDeviceExtension.fb_clip_y;
    kmiDeviceExtension.fb_clip_x = saved_clip_x;
    kmiDeviceExtension.fb_clip_y = saved_clip_y;
    kmiStartRenderTextureEntry(&kmiTextureRenderParam);
    timeout = kmiDeviceExtension.vsync_count = 0;
    while (kmiDeviceExtension.render_busy != 0) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count >
            *(&kmiDeviceExtension.render_timeout)) {
            timeout = 1;
            break;
        }
    }
    if (timeout) {
        kmiDeviceExtension.texture_render = 0;
#ifdef NONMATCHING
        return (KMSTATUS)&kmiDeviceExtension.render_timeout;
#else
        /* R0 still holds &render_timeout */
        return; /* NOLINT(clang-diagnostic-return-mismatch) */
#endif
    }
    slot &= 1;
    kmiWriteRegister(SOFT_RESET, RESET_TA);
    kmiWriteRegister(SOFT_RESET, 0);
    kmiWriteRegister(TA_OL_BASE, kmiDeviceExtension.ta_bank[slot].ol_base);
    kmiWriteRegister(TA_OL_LIMIT, kmiDeviceExtension.ta_bank[slot].ol_limit);
    kmiWriteRegister(TA_ISP_BASE, kmiDeviceExtension.ta_bank[slot].isp_base);
    kmiWriteRegister(TA_ISP_LIMIT, kmiDeviceExtension.ta_bank[slot].isp_limit);
    kmiWriteRegister(TA_NEXT_OPB_INIT,
                     kmiDeviceExtension.ta_bank[slot].next_opb_init);
    kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
    kmiReadRegister(TA_LIST_INIT);
    kmiDeviceExtension.lists_done = 0;
    kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
    kmiDeviceExtension.slots_held = kmiDeviceExtension.ta_busy = 1;
    kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] = SLOT_IN_TA;
    return KMSTATUS_SUCCESS;
}

/* describe in surface the frame buffer at fb_start[vertex_bank], as a stride
 * texture KM_MAPSIZE_1024 texels on a side. surface's BitDepth becomes
 * KMI_BITDEPTH_16, and its fSurfaceFlags KM_SURFACEFLAGS_STRIDE alone. its
 * dwTextureSize is the display's pixels at TEXEL_BYTES each. its pSurface is
 * fb_start[vertex_bank] << 3. a KM_DSPBPP_RGB565 frame buffer gives
 * KM_PIXELFORMAT_RGB565, and KM_DSPBPP_RGB555 or KM_DSPBPP_ARGB1555 gives
 * KM_PIXELFORMAT_ARGB1555. any other leaves surface as it was, and
 * kmSetFramebufferTexture returns KMSTATUS_INVALID_TEXTURE_TYPE. otherwise it
 * returns KMSTATUS_SUCCESS */
KMSTATUS kmSetFramebufferTexture(PKMSURFACEDESC surface)
{
    KMINT32 width;
    KMINT32 height;

    if (kmiDeviceExtension.video_mode == KM_VGA) {
        width = 640;
        height = 480;
    } else {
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
    switch (kmiDeviceExtension.bpp) {
    case KM_DSPBPP_ARGB1555:
        surface->BitDepth = KMI_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_ARGB1555;
        break;
    case KM_DSPBPP_RGB565:
        surface->BitDepth = KMI_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_RGB565;
        break;
    case KM_DSPBPP_RGB555:
        surface->BitDepth = KMI_BITDEPTH_16;
        surface->PixelFormat = KM_PIXELFORMAT_ARGB1555;
        break;
    case KM_DSPBPP_ARGB8888:
    case KM_DSPBPP_RGB888:
    default:
        return KMSTATUS_INVALID_TEXTURE_TYPE;
        break;
    }
    surface->SurfaceType = KM_SURFACETYPE_TEXTURE;
    surface->u0.USize = KM_MAPSIZE_1024;
    surface->u1.VSize = KM_MAPSIZE_1024;
    surface->uSize.dwTextureSize = width * height * TEXEL_BYTES;
    surface->fSurfaceFlags = KM_SURFACEFLAGS_STRIDE;
    surface->pSurface =
        (PKMDWORD)(kmiDeviceExtension.fb_start[vertex_bank] << 3);
    return KMSTATUS_SUCCESS;
}

void kmResetPointer(void)
{
    KMDWORD bank;

    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        bank = kmiDeviceExtension.write_slot & 1;
        kmiWriteRegister(SOFT_RESET, RESET_TA);
        kmiWriteRegister(SOFT_RESET, 0);
        kmiWriteRegister(TA_OL_BASE, kmiDeviceExtension.ta_bank[bank].ol_base);
        kmiWriteRegister(TA_OL_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].ol_limit);
        kmiWriteRegister(TA_ISP_BASE,
                         kmiDeviceExtension.ta_bank[bank].isp_base);
        kmiWriteRegister(TA_ISP_LIMIT,
                         kmiDeviceExtension.ta_bank[bank].isp_limit);
        kmiWriteRegister(TA_NEXT_OPB_INIT,
                         kmiDeviceExtension.ta_bank[bank].next_opb_init);
        kmiWriteRegister(TA_LIST_INIT, INIT_LISTS);
        kmiReadRegister(TA_LIST_INIT);
        kmiDeviceExtension.lists_done = 0;
        kmiDeviceExtension.lists_sent = kmiDeviceExtension.lists_used;
    }
    kmiFlipVertexBuffer(vertex_bank);
}
