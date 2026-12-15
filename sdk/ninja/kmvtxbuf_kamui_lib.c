/* Kamui's vertex buffer, the tile accelerator's two buffers and the
 * configuration that makes them */
/* kamui.h then declares kmi_list_bases as a struct kmi_list_bases for each
 * bank, rather than a row of five pointers */
#define KMI_LIST_BASE_RECORDS
#include <fballoc.h>
#include <kamui.h>
#include <sg_xpt.h>

/* the tile accelerator's polygon input. kmFlushVertexBuffer sends a list there
 * by DMA. under KM_LATENCYMODEL_2V, the list a NOBUF model sends unbuffered has
 * it as its base */
#define TA_INPUT 0x10000000UL

/* the video chip's registers, as the offsets kmiWriteRegister takes */
#define SOFT_RESET 0x008
#define TA_OL_BASE 0x124
#define TA_ISP_BASE 0x128
#define TA_OL_LIMIT 0x12c
#define TA_ISP_LIMIT 0x130
#define TA_LIST_INIT 0x144
#define TA_NEXT_OPB_INIT 0x164

/* the vsync_count past which a wait for the tile accelerator or the renderer
 * to finish gives up */
#define BUSY_TIMEOUT 10

/* the most ta_buffer_size can be. kmSetSystemConfiguration allows
 * TA_BUFFER_MOST_16MB with EnableTexture16MB. kmCreateVertexBuffer and
 * kmCreateTABuffer take frame_buffer_size off TA_BUFFER_MOST first */
#define TA_BUFFER_MOST 0x200000
#define TA_BUFFER_MOST_16MB 0x400000
/* the fewest list words kmCreateVertexBuffer sizes the TA buffers for */
#define LEAST_LIST_WORDS 0x10000

/* the bits of ta_options that kmiGetPackOBPParam carries into the options
 * word */
#define TA_OPTIONS_KEPT 0xff
/* the bits of a KMVERTEXBUFMODEL that hold the ListType of the list a NOBUF
 * model sends unbuffered */
#define VBUF_MODEL_LIST 15

/* a list's bit in lists_used and fActiveList, by its ListType */
#define LIST_BIT(list) (1 << (list))

/* the TSP word of the header kmiCopyDummyGlobalData opens a list with: no fog,
 * and a D adjust of KM_MIPMAP_D_ADJUST_1_00 */
#define HEADER_TSP                                                             \
    (((KMDWORD)KM_NOFOG << TSP_FOG_SHIFT) |                                    \
     ((KMDWORD)KM_MIPMAP_D_ADJUST_1_00 << TSP_MIPMAP_D_SHIFT))

/* how many words kmiDummyOpaque holds. kmRender can add it to the opaque
 * list */
#define DUMMY_OPAQUE_WORDS (sizeof(struct dummy_polygon) / sizeof(KMDWORD))
/* the words each list keeps past its list_limit. kmCreateVertexBuffer and
 * kmSetSystemConfiguration take them out of each list's size.
 * kmiGetVertexBasePointer then places them after the list */
#define LIST_SPARE_WORDS 16
/* the words an opaque list needs for its header, kmiDummyOpaque and
 * LIST_SPARE_WORDS. on a chip with KMI_CAP_DUMMY_OPAQUE,
 * kmSetSystemConfiguration adds that many words to an opaque list any
 * smaller */
#define DUMMY_OPAQUE_SHARE                                                     \
    (LIST_HEADER_WORDS + DUMMY_OPAQUE_WORDS + LIST_SPARE_WORDS)

/* a list's object pointer block size code: no blocks, or blocks of 8, 16 or
 * 32 words */
#define OPB_NONE 0
#define OPB_8 1
#define OPB_16 2
#define OPB_32 3
/* the bytes of a region array entry, as tactrl_kamui_lib.c's struct
 * region_entry lays it out. it holds a control word, then where each list's
 * object pointer blocks for the tile start */
#define REGION_ENTRY_BYTES 24

/* OPB_FIELD places list's two-bit block size code in the options word.
 * OPB_CODE extracts it */
#define OPB_FIELD(code, list)                                                  \
    (((code) << OPB_SHIFT(list)) & (3UL << OPB_SHIFT(list)))
#define OPB_CODE(options, list) (((options) >> OPB_SHIFT(list)) & 3)

struct kmi_system_config kmiSystemConfig;
KMCURRENTLISTSTATE kmiCurrentListState;
PKMDWORD *kmiVertexBuff;
PKMDWORD *kmiCurrentVertexBuff;
PKMDWORD *kmiDstVertexBuffer;
PKMDWORD *kmi_banks[2];
struct kmi_list_bases kmi_list_bases[2];
PKMDWORD kmi_write_pointers[KMI_LISTS];
PKMDWORD kmi_list_starts[KMI_LISTS];
KMDWORD kmiCurrentListType;
/* the tile accelerator's two buffers, as the last kmCreateVertexBuffer or
 * kmCreateTABuffer allocated them, for kmDiscardVertexBuffer to free.
 * kmSetSystemConfiguration doesn't record its own here */
static PKMDWORD ta_buffers[2];
/* how many header words each list starts with, by ListType: LIST_HEADER_WORDS
 * for a list kmiCopyDummyGlobalData opens, else 0. a list's write pointer
 * starts past them */
static KMDWORD header_words[KMI_LISTS];
/* the KMI_CONFIG_ bit of each request recorded so far, or KMI_CONFIGURED once
 * the configuration is made */
static KMDWORD config_flags = 0;
/* 1 while the lists go straight to the tile accelerator, as kmCreateTABuffer
 * and KM_CONFIGFLAG_USEDIRECTMODE send them, else 0 */
static KMDWORD direct_mode = 0;

KMDWORD kmiChkActiveListType(KMDWORD opaque, KMDWORD opaque_modifier,
                             KMDWORD translucent, KMDWORD translucent_modifier,
                             KMDWORD punchthrough);
KMDWORD kmiGetPackOBPParam(KMDWORD opaque, KMDWORD opaque_modifier,
                           KMDWORD translucent, KMDWORD translucent_modifier,
                           KMDWORD punchthrough, KMDWORD direct);
void kmiCopyDummyGlobalData(KMDWORD bank_count);
void kmiGetNativeRegOBPSize(KMDWORD options);
KMSTATUS kmiGetVertexBasePointer(KMDWORD opaque, KMDWORD opaque_modifier,
                                 KMDWORD translucent,
                                 KMDWORD translucent_modifier,
                                 KMDWORD punchthrough, KMDWORD words,
                                 KMDWORD bank_count);

/* the address of the current list's write pointer, kmiCurrentVertexBuff's
 * entry for kmiCurrentListType */
PKMDWORD *kmiGetDstVertexBuffer(void)
{
    return &kmiCurrentVertexBuff[kmiCurrentListType];
}

KMSTATUS kmCreateVertexBuffer(PKMVERTEXBUFFDESC pBufferDesc,
                              KMINT32 OpaquePolygonBuffer,
                              KMINT32 OpaqueModifierBuffer,
                              KMINT32 TransPolygonBuffer,
                              KMINT32 TransModifierBuffer)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMDWORD sizes[4];
    KMDWORD opb_words[4] = {0, 8, 16, 32};
    KMDWORD i;
    KMDWORD bank_count = 2;
    KMDWORD lists;
    KMDWORD words;
    KMDWORD options;
    KMDWORD available;
    KMDWORD total;

    kmiSystemConfig.buffer_mode = KMI_BUFFERS_VERTEX;
    if (kmiDeviceExtension.capabilities & KMI_CAP_DUMMY_OPAQUE) {
        OpaquePolygonBuffer += DUMMY_OPAQUE_WORDS;
    }
    kmiSystemConfig.buffer = pBufferDesc;
    kmiSystemConfig.opaque = OpaquePolygonBuffer;
    kmiSystemConfig.opaque_modifier = OpaqueModifierBuffer;
    kmiSystemConfig.translucent = TransPolygonBuffer;
    kmiSystemConfig.translucent_modifier = TransModifierBuffer;
    if (kmiGetSysConfigFlag() == KMI_CONFIGURED) {
        /* @bug the lists in use and their block size codes come from the
         * sizes as given, and LIST_SPARE_WORDS comes off them only after. a
         * size of exactly LIST_SPARE_WORDS is then in use with 0 words.
         * kmiGetVertexBasePointer gives a buffered list of 0 words a null
         * base, and kmiCopyDummyGlobalData writes the list's header through
         * it. a nonzero size below LIST_SPARE_WORDS wraps.
         * kmSetSystemConfiguration takes the spare words off first */
        lists =
            kmiChkActiveListType(OpaquePolygonBuffer, OpaqueModifierBuffer,
                                 TransPolygonBuffer, TransModifierBuffer, 0);
        pBufferDesc->fActiveList = kmiDeviceExtension.lists_used;
        direct_mode = 0;
        for (i = 0; i < 4; i++) {
            header_words[i] = 0;
        }
        options =
            kmiGetPackOBPParam(OpaquePolygonBuffer, OpaqueModifierBuffer,
                               TransPolygonBuffer, TransModifierBuffer, 0, 0);
        kmiGetNativeRegOBPSize(options);
        total = OpaquePolygonBuffer + OpaqueModifierBuffer +
                TransPolygonBuffer + TransModifierBuffer;
        words = total + (lists * 8) + 160;
        sizes[0] = OpaquePolygonBuffer;
        sizes[1] = OpaqueModifierBuffer;
        sizes[2] = TransPolygonBuffer;
        sizes[3] = TransModifierBuffer;
        if (sizes[0]) {
            sizes[0] -= LIST_SPARE_WORDS;
        }
        for (i = 1; i < 4; i++) {
            if (sizes[i]) {
                sizes[i] -= LIST_SPARE_WORDS;
            }
        }
        kmiSystemConfig.opaque = sizes[0];
        kmiSystemConfig.opaque_modifier = sizes[1];
        kmiSystemConfig.translucent = sizes[2];
        kmiSystemConfig.translucent_modifier = sizes[3];
        OpaquePolygonBuffer = sizes[0];
        OpaqueModifierBuffer = sizes[1];
        TransPolygonBuffer = sizes[2];
        TransModifierBuffer = sizes[3];
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
            bank_count = 1;
        }
        status = kmiGetVertexBasePointer(
            OpaquePolygonBuffer, OpaqueModifierBuffer, TransPolygonBuffer,
            TransModifierBuffer, 0, words, bank_count);
        if (status) {
            return status;
        }
        kmiGetDisplayData(DISPLAY_BPP, kmiSystemConfig.strip_buffer,
                          kmiSystemConfig.request[0].height);
        if (total < LEAST_LIST_WORDS) {
            total = LEAST_LIST_WORDS;
        }
        kmiSystemConfig.ta_buffer_size =
            (total * 4) + kmiSystemConfig.region_opb_size;
        available = TA_BUFFER_MOST - kmiSystemConfig.frame_buffer_size;
        if (kmiSystemConfig.ta_buffer_size > available) {
            kmiSystemConfig.ta_buffer_size = available;
        }
        status = kmiTAallocEx(kmiSystemConfig.ta_buffer_size, &ta_buffers[0],
                              &ta_buffers[1]);
        if (status) {
            return status;
        }
        kmiDeviceExtension.ta_buffer_size = kmiSystemConfig.ta_buffer_size;
        kmiSetTAEnvironment(
            kmiDeviceExtension.ta_layout[0].region_array >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].object_list >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].isp_params >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].tsp_params >> TA_UNIT_SHIFT,
            options & ~kmiSystemConfig.strip_buffer, 0);
        kmi_write_pointers[0] = kmi_list_bases[0].opaque;
        kmi_write_pointers[1] = kmi_list_bases[0].opaque_modifier;
        kmi_write_pointers[2] = kmi_list_bases[0].translucent;
        kmi_write_pointers[3] = kmi_list_bases[0].translucent_modifier;
        for (i = 0; i < 4; i++) {
            kmi_list_starts[i] = kmi_write_pointers[i];
        }
        do {
        } while (0);
        kmiCurrentListState.ListType = 0;
        kmiCurrentListState.GlobalParamSize = 0;
        kmiCurrentListState.Reserved0 = 0;
        kmiCurrentListState.VertexBank = 0;
        kmiVertexBuff = (PKMDWORD *)kmi_list_bases;
        kmiCurrentVertexBuff = kmi_write_pointers;
        for (i = 0; i < bank_count; i++) {
            kmi_banks[i] = (PKMDWORD *)&kmi_list_bases[i];
        }
        kmiCopyDummyGlobalData(bank_count);
        for (i = 0; i < 4; i++) {
            kmiCurrentVertexBuff[i] += header_words[i];
        }
        pBufferDesc->pCurrentPtr = kmi_write_pointers;
        pBufferDesc->pGlobalParam = &kmiGlobalWork->control;
        pBufferDesc->pCurrentListState = &kmiCurrentListState;
        pBufferDesc->ppBuffer = kmi_banks;
    } else if (kmiAddSysConfigFlag(KMI_CONFIG_VERTEX_BUFFER) ==
               KMI_CONFIG_ALL) {
        kmiSetSysConfigFlag(KMI_CONFIGURED);
        status = kmiAllocSysConfig(kmiSystemConfig.buffer_mode);
    }
    return status;
}

void kmiFlipVertexBuffer(KMDWORD bank)
{
    KMDWORD i;

    if (kmiDeviceExtension.latency_model != KM_LATENCYMODEL_2V) {
        kmiVertexBuff = (PKMDWORD *)&kmi_list_bases[bank];
    } else {
        kmiVertexBuff = (PKMDWORD *)&kmi_list_bases[0];
    }
    kmiCurrentVertexBuff[0] = kmiVertexBuff[0];
    kmiCurrentVertexBuff[1] = kmiVertexBuff[1];
    kmiCurrentVertexBuff[2] = kmiVertexBuff[2];
    kmiCurrentVertexBuff[3] = kmiVertexBuff[3];
    kmiCurrentVertexBuff[4] = kmiVertexBuff[4];
    for (i = 0; i < KMI_LISTS; i++) {
        kmi_list_starts[i] = kmiCurrentVertexBuff[i];
    }
    kmiCurrentListState.VertexBank = bank & 1;
    for (i = 0; i < KMI_LISTS; i++) {
        kmiCurrentVertexBuff[i] += header_words[i];
    }
}

KMSTATUS kmFlushVertexBuffer(KMINT32 ListType)
{
    KMDWORD *handle;
    KMDWORD bytes =
        (kmiCurrentVertexBuff[ListType] - kmi_list_starts[ListType]) * 4;

    do {
    } while (0);
    while (kmiDMAtoTARequest(TA_INPUT, kmi_list_starts[ListType], bytes,
                             DMA_SOURCE_UP, &handle) == DMA_QUEUE_FULL) {
    }
    kmiCurrentVertexBuff[ListType] =
        kmi_list_starts[ListType] + header_words[ListType];
    /* @bug for a list with no words, kmiDMAtoTARequest returns DMA_EMPTY and
     * doesn't set handle. this line reads through it unset */
    kmiDeviceExtension.flush_dma = *handle;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmQueryFinishFlushVertexBuffer(void)
{
    if (kmiQueryFinishDMA(kmiDeviceExtension.flush_dma) != TRUE) {
        return KMSTATUS_LAST_LIST_UNDER_DMA;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmCreateTABuffer(PKMVERTEXBUFFDESC pBufferDesc, KMINT32 TABuffer)
{
    KMDWORD lists[4];
    KMDWORD options;
    KMDWORD available;
    KMSTATUS status;

    kmiSystemConfig.buffer_mode = KMI_BUFFERS_TA;
    kmiSystemConfig.buffer = pBufferDesc;
    kmiSystemConfig.ta_buffer_size = TABuffer;
    if (kmiGetSysConfigFlag() == KMI_CONFIGURED) {
        direct_mode = 1;
        kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
        kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
            SLOT_IN_TA;
        *(volatile long *)&kmiDeviceExtension.ta_busy = 0;
        kmiDeviceExtension.flip_pending = 1;
        lists[0] = pBufferDesc->fActiveList & LIST_BIT(KM_OPAQUE_POLYGON);
        lists[1] = pBufferDesc->fActiveList & LIST_BIT(KM_OPAQUE_MODIFIER);
        lists[2] = pBufferDesc->fActiveList & LIST_BIT(KM_TRANS_POLYGON);
        lists[3] = pBufferDesc->fActiveList & LIST_BIT(KM_TRANS_MODIFIER);
        kmiChkActiveListType(lists[0], lists[1], lists[2], lists[3], 0);
        options =
            kmiGetPackOBPParam(lists[0], lists[1], lists[2], lists[3], 0, 1);
        kmiGetNativeRegOBPSize(options);
        kmiSystemConfig.ta_buffer_size = kmiSystemConfig.ta_buffer_size >> 1;
        kmiGetDisplayData(DISPLAY_BPP, kmiSystemConfig.strip_buffer,
                          kmiSystemConfig.request[0].height);
        available = TA_BUFFER_MOST - kmiSystemConfig.frame_buffer_size;
        if (kmiSystemConfig.ta_buffer_size > available) {
            kmiSystemConfig.ta_buffer_size = available;
        }
        status = kmiTAallocEx(kmiSystemConfig.ta_buffer_size, &ta_buffers[0],
                              &ta_buffers[1]);
        if (status) {
            return status;
        }
        kmiDeviceExtension.ta_buffer_size = kmiSystemConfig.ta_buffer_size;
        kmiSetTAEnvironment(
            kmiDeviceExtension.ta_layout[0].region_array >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].object_list >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].isp_params >> TA_UNIT_SHIFT,
            kmiDeviceExtension.ta_layout[0].tsp_params >> TA_UNIT_SHIFT,
            options & ~kmiSystemConfig.strip_buffer, 0);
        kmiDeviceExtension.ta_busy = 1;
    } else {
#ifdef NONMATCHING
        /* the port sets status to KMSTATUS_SUCCESS first, for the @bug below */
        status = KMSTATUS_SUCCESS;
#endif
        /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
        if (kmiAddSysConfigFlag(KMI_CONFIG_VERTEX_BUFFER) == KMI_CONFIG_ALL) {
            kmiSetSysConfigFlag(KMI_CONFIGURED);
            status = kmiAllocSysConfig(kmiSystemConfig.buffer_mode);
        }
    }
    /* @bug where the request leaves the configuration flag word short of
     * KMI_CONFIG_ALL, it returns status unset */
    return status;
}

KMSTATUS kmDiscardVertexBuffer(PKMVERTEXBUFFDESC pBufferDesc)
{
    KMSTATUS status;
    int i;

    do {
    } while (0);
    status = kmiFBfreeEx(ta_buffers[0], ta_buffers[1]);
    if (status) {
        return status;
    }
    for (i = 0; i < KMI_LISTS; i++) {
        header_words[i] = 0;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeLatencyModel(KMLATENCYMODEL LatencyModel,
                              KMVERTEXBUFMODEL VbufModel)
{
    kmiDeviceExtension.vsync_count = 0;
    while (kmiDeviceExtension.ta_busy) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count > BUSY_TIMEOUT) {
            break;
        }
    }
    kmiDeviceExtension.latency_model = LatencyModel;
    kmiDeviceExtension.vertex_buffer_model = VbufModel;
    kmiDeviceExtension.vertex_buffer_list = VbufModel & VBUF_MODEL_LIST;
    kmiDeviceExtension.slot_state[0] = SLOT_FILLING;
    kmiDeviceExtension.slot_state[1] = SLOT_FREE;
    kmiDeviceExtension.slot_state[2] = SLOT_FREE;
    kmiDeviceExtension.slot_state[3] = SLOT_FREE;
    kmiDeviceExtension.write_slot = 0;
    kmiDeviceExtension.render_slot = 0;
    kmiDeviceExtension.ta_slot = 0;
    return KMSTATUS_SUCCESS;
}

KMDWORD kmGetCurrentVertexOffset(KMINT32 ListType)
{
    return kmiCurrentVertexBuff[ListType] - kmi_list_starts[ListType];
}

KMSTATUS kmChangeVertexOffset(KMINT32 ListType, KMDWORD VertexOffset)
{
    kmiCurrentVertexBuff[ListType] = kmi_list_starts[ListType] + VertexOffset;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmChangeVertexPCW(KMINT32 ListType, KMDWORD VertexPCW, KMDWORD IncPtr)
{
    kmiDstVertexBuffer = &kmiCurrentVertexBuff[ListType];
    kmiMemCopy8(*kmiDstVertexBuffer, &VertexPCW, 4);
    *kmiDstVertexBuffer += IncPtr;
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmSetSystemConfiguration(PKMSYSTEMCONFIGSTRUCT pSystemConfigStruct)
{
    KMFLOAT shares[KMI_LISTS];
    KMFLOAT sum = 0;
    KMDWORD bank_count = 2;
    KMDWORD clear;
    KMDWORD strip_buffer;
    KMDWORD wait_vsync;
    KMDWORD available;
    KMDWORD i;
    KMDWORD total;
    KMDWORD largest_index;
    KMDWORD sizes[KMI_LISTS];
    PKMDWORD buffers[2];
    KMDWORD direct_lists[KMI_LISTS];
    KMDWORD options;
    KMDWORD *opaque;
    KMDWORD *opaque_modifier;
    KMDWORD *translucent;
    KMDWORD *translucent_modifier;
    KMDWORD *punchthrough;
    long largest;
    KMDWORD excess;
    KMDWORD *size;
    KMSTATUS status;

    kmiFBinit();
    kmiDiscardRenderPipeline();
    do {
    } while (0);
    kmiSystemConfig.buffer_mode = KMI_BUFFERS_MADE;
    if (pSystemConfigStruct->flags & KM_CONFIGFLAG_ENABLE_CLEAR_FRAMEBUFFER) {
        clear = 1;
    } else {
        clear = 0;
    }
    if (pSystemConfigStruct->flags & KM_CONFIGFLAG_NOWAITVSYNC) {
        wait_vsync = 0;
    } else {
        wait_vsync = 1;
    }
    if (pSystemConfigStruct->flags & KM_CONFIGFLAG_ENABLE_STRIPBUFFER) {
        strip_buffer = 1;
    } else {
        strip_buffer = 0;
    }
    if (pSystemConfigStruct->flags & KM_CONFIGFLAG_NOWAIT_FINISH_TEXTUREDMA) {
        kmiDeviceExtension.frame_dma_wait = 0;
    } else {
        kmiDeviceExtension.frame_dma_wait = 1;
    }
    kmiGetDisplayData(DISPLAY_BPP, strip_buffer, pSystemConfigStruct->nHeight);
    if (!(pSystemConfigStruct->flags & KM_CONFIGFLAG_USEDIRECTMODE)) {
        direct_mode = 0;
        if (pSystemConfigStruct->flags & KM_CONFIGFLAG_ENABLE_2V_LATENCY) {
            kmiDeviceExtension.latency_model = KM_LATENCYMODEL_2V;
            kmiDeviceExtension.frame_dma_wait = 1;
        } else {
            kmiDeviceExtension.latency_model = KM_LATENCYMODEL_3V;
        }
        kmChangeLatencyModel(kmiDeviceExtension.latency_model,
                             pSystemConfigStruct->nVbufModel);
        available = pSystemConfigStruct->nVertexBufferSize;
        kmiDeviceExtension.vertex_base =
            (KMDWORD)pSystemConfigStruct->pVertexBuffer;
        if (*(KMDWORD *)&kmiDeviceExtension.vertex_base & 31) {
            available -=
                32 - (*(KMDWORD *)&kmiDeviceExtension.vertex_base & 31);
            kmiDeviceExtension.vertex_base =
                (*(KMDWORD *)&kmiDeviceExtension.vertex_base + 31) & ~31UL;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
            available >>= 1;
        }
        for (i = 0; i < KMI_LISTS; i++) {
            sizes[i] = 0;
        }
        for (i = 0; i < KMI_LISTS; i++) {
            sum += pSystemConfigStruct->fBufferSize[i];
        }
        if (sum > 100.0F) {
            for (i = 0; i < KMI_LISTS; i++) {
                shares[i] = pSystemConfigStruct->fBufferSize[i] * 100.0F / sum;
            }
        } else {
            for (i = 0; i < KMI_LISTS; i++) {
                shares[i] = pSystemConfigStruct->fBufferSize[i];
            }
        }
        for (i = 0; i < KMI_LISTS; i++) {
            sizes[i] = (KMDWORD)(shares[i] * available / 100.0F) & ~7UL;
        }
        if (kmiDeviceExtension.capabilities & KMI_CAP_DUMMY_OPAQUE) {
            if (sizes[0] < DUMMY_OPAQUE_SHARE) {
                sizes[0] += DUMMY_OPAQUE_SHARE;
            }
        }
        total = 0;
        largest = -1;
#ifdef NONMATCHING
        /* the port starts largest_index at the opaque list, where the @bug
         * below leaves it unset */
        largest_index = 0;
#endif
        for (i = 0; i < KMI_LISTS; i++) {
            size = &sizes[i];
            total += *size;
            if (*(long *)size > largest) {
                largest_index = i;
                largest = sizes[i];
            }
        }
        if (total > available) {
            excess = total - available;
            /* @bug the signed test above holds for no size with its top bit
             * set. when every size has that bit, largest_index is unset here.
             * a size has it when its share comes to -1 word or less, as a
             * negative fBufferSize can make it */
            sizes[largest_index] = sizes[largest_index] - excess;
            sizes[largest_index] &= ~31UL;
        }
        if (sizes[0]) {
            sizes[0] -= LIST_SPARE_WORDS;
        }
        for (i = 1; i < KMI_LISTS; i++) {
            if (sizes[i]) {
                sizes[i] -= LIST_SPARE_WORDS;
            }
        }
        kmiSystemConfig.buffer = pSystemConfigStruct->pBufferDesc;
        kmiSystemConfig.opaque = sizes[0];
        kmiSystemConfig.opaque_modifier = sizes[1];
        kmiSystemConfig.translucent = sizes[2];
        kmiSystemConfig.translucent_modifier = sizes[3];
        kmiSystemConfig.punchthrough = sizes[4];
        translucent_modifier = &sizes[3];
        opaque_modifier = &sizes[1];
        opaque = &sizes[0];
        translucent = &sizes[2];
        punchthrough = &sizes[4];
        kmiChkActiveListType(*opaque, *opaque_modifier, *translucent,
                             *translucent_modifier, *punchthrough);
        pSystemConfigStruct->pBufferDesc->fActiveList =
            kmiDeviceExtension.lists_used;
        for (i = 0; i < KMI_LISTS; i++) {
            header_words[i] = 0;
        }
        options = kmiGetPackOBPParam(sizes[0], sizes[1], sizes[2], sizes[3],
                                     sizes[4], 0);
        kmiGetNativeRegOBPSize(options);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
            bank_count = 1;
        }
        kmiGetVertexBasePointer(sizes[0], sizes[1], sizes[2], sizes[3],
                                sizes[4], 0, bank_count);
        kmi_write_pointers[0] = kmi_list_bases[0].opaque;
        kmi_write_pointers[1] = kmi_list_bases[0].opaque_modifier;
        kmi_write_pointers[2] = kmi_list_bases[0].translucent;
        kmi_write_pointers[3] = kmi_list_bases[0].translucent_modifier;
        kmi_write_pointers[4] = kmi_list_bases[0].punchthrough;
        for (i = 0; i < KMI_LISTS; i++) {
            kmi_list_starts[i] = kmi_write_pointers[i];
        }
        kmiCurrentListState.ListType = 0;
        kmiCurrentListState.GlobalParamSize = 0;
        kmiCurrentListState.Reserved0 = 0;
        kmiCurrentListState.VertexBank = 0;
        kmiVertexBuff = (PKMDWORD *)kmi_list_bases;
        kmiCurrentVertexBuff = kmi_write_pointers;
        for (i = 0; i < bank_count; i++) {
            kmi_banks[i] = (PKMDWORD *)&kmi_list_bases[i];
        }
        kmiCopyDummyGlobalData(bank_count);
        for (i = 0; i < KMI_LISTS; i++) {
            kmiCurrentVertexBuff[i] += header_words[i];
        }
    } else {
        kmiDeviceExtension.frame_dma_wait = 1;
        direct_mode = 1;
        kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
        kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
            SLOT_IN_TA;
        kmiDeviceExtension.ta_busy = 0;
        kmiDeviceExtension.flip_pending = 1;
        direct_lists[0] = pSystemConfigStruct->pBufferDesc->fActiveList &
                          LIST_BIT(KM_OPAQUE_POLYGON);
        direct_lists[1] = pSystemConfigStruct->pBufferDesc->fActiveList &
                          LIST_BIT(KM_OPAQUE_MODIFIER);
        direct_lists[2] = pSystemConfigStruct->pBufferDesc->fActiveList &
                          LIST_BIT(KM_TRANS_POLYGON);
        direct_lists[3] = pSystemConfigStruct->pBufferDesc->fActiveList &
                          LIST_BIT(KM_TRANS_MODIFIER);
        direct_lists[4] = pSystemConfigStruct->pBufferDesc->fActiveList &
                          LIST_BIT(KM_PUNCHTHROUGH_POLYGON);
        kmiChkActiveListType(direct_lists[0], direct_lists[1], direct_lists[2],
                             direct_lists[3], direct_lists[4]);
        options = kmiGetPackOBPParam(direct_lists[0], direct_lists[1],
                                     direct_lists[2], direct_lists[3],
                                     direct_lists[4], 1);
        kmiGetNativeRegOBPSize(options);
    }
    kmiSystemConfig.texture_size = pSystemConfigStruct->nTextureMemorySize;
    if (kmiSystemConfig.texture_size & 7) {
        kmiSystemConfig.texture_size += 7;
        kmiSystemConfig.texture_size &= ~7UL;
    }
    kmiSystemConfig.ta_buffer_size = (kmiDeviceExtension.texture_memory_size -
                                      (kmiSystemConfig.texture_size * 4) -
                                      (kmiSystemConfig.frame_buffer_size * 2)) /
                                     2;
    if (kmiGetProfileInt("HARDWARE", "EnableTexture16MB", 0) == 1) {
        if (kmiSystemConfig.ta_buffer_size > TA_BUFFER_MOST_16MB) {
            kmiSystemConfig.ta_buffer_size = TA_BUFFER_MOST_16MB;
        }
    } else {
        if (kmiSystemConfig.ta_buffer_size > TA_BUFFER_MOST) {
            kmiSystemConfig.ta_buffer_size = TA_BUFFER_MOST;
        }
    }
    available = kmiSystemConfig.ta_buffer_size;
    if (available < kmiSystemConfig.region_opb_size) {
        return KMSTATUS_NOT_ENOUGH_MEMORY;
    }
    status = kmiTAallocEx(available, &buffers[0], &buffers[1]);
    if (status) {
        return status;
    }
    kmiDeviceExtension.ta_buffer_size = kmiSystemConfig.ta_buffer_size;
    kmiSetTAEnvironment(
        kmiDeviceExtension.ta_layout[0].region_array >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].object_list >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].isp_params >> TA_UNIT_SHIFT,
        kmiDeviceExtension.ta_layout[0].tsp_params >> TA_UNIT_SHIFT,
        options & ~strip_buffer, 0);
    if (pSystemConfigStruct->flags & KM_CONFIGFLAG_USEDIRECTMODE) {
        kmiDeviceExtension.ta_busy = 1;
    }
    pSystemConfigStruct->pBufferDesc->pCurrentPtr = kmi_write_pointers;
    pSystemConfigStruct->pBufferDesc->pGlobalParam = &kmiGlobalWork->control;
    pSystemConfigStruct->pBufferDesc->pCurrentListState = &kmiCurrentListState;
    pSystemConfigStruct->pBufferDesc->ppBuffer = kmi_banks;
    kmiSystemConfig.strip_buffer = strip_buffer;
    kmiDeviceExtension.strip_buffer = strip_buffer;
    kmiSystemConfig.request[0].surface =
        pSystemConfigStruct->ppSurfaceDescArray[0];
    kmiSystemConfig.request[0].width = pSystemConfigStruct->nWidth;
    kmiSystemConfig.request[0].height = pSystemConfigStruct->nHeight;
    kmiSystemConfig.request[0].clear = clear;
    kmiSystemConfig.request[1].surface =
        pSystemConfigStruct->ppSurfaceDescArray[1];
    kmiSystemConfig.request[1].width = pSystemConfigStruct->nWidth;
    kmiSystemConfig.request[1].height = pSystemConfigStruct->nHeight;
    kmiSystemConfig.request[1].clear = clear;
    kmiSystemConfig.front = pSystemConfigStruct->ppSurfaceDescArray[0];
    kmiSystemConfig.back = pSystemConfigStruct->ppSurfaceDescArray[1];
    kmiSystemConfig.wait_vsync = wait_vsync;
    if (0) {
        if (clear) {
        }
    }
    kmiSetSysConfigFlag(KMI_CONFIGURED);
    status = kmiAllocSysConfig(kmiSystemConfig.buffer_mode);
    return status;
}

/* set kmiDeviceExtension.lists_used to the LIST_BIT of each list whose size
 * isn't 0. under KM_LATENCYMODEL_2V, the list a NOBUF model sends unbuffered is
 * in use even at size 0. it returns the number of lists in use */
KMDWORD kmiChkActiveListType(KMDWORD opaque, KMDWORD opaque_modifier,
                             KMDWORD translucent, KMDWORD translucent_modifier,
                             KMDWORD punchthrough)
{
    KMDWORD unbuffered[KMI_LISTS];
    KMDWORD i;
    KMDWORD count = 0;

    for (i = 0; i < KMI_LISTS; i++) {
        unbuffered[i] = 0;
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_OPAQUE) {
            unbuffered[KM_OPAQUE_POLYGON] = 1;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER) {
            unbuffered[KM_OPAQUE_MODIFIER] = 1;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_TRANS) {
            unbuffered[KM_TRANS_POLYGON] = 1;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER) {
            unbuffered[KM_TRANS_MODIFIER] = 1;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH) {
            unbuffered[KM_PUNCHTHROUGH_POLYGON] = 1;
        }
    }
    opaque += unbuffered[KM_OPAQUE_POLYGON];
    opaque_modifier += unbuffered[KM_OPAQUE_MODIFIER];
    translucent += unbuffered[KM_TRANS_POLYGON];
    translucent_modifier += unbuffered[KM_TRANS_MODIFIER];
    punchthrough += unbuffered[KM_PUNCHTHROUGH_POLYGON];
    kmiDeviceExtension.lists_used = 0;
    if (opaque) {
        kmiDeviceExtension.lists_used |= LIST_BIT(KM_OPAQUE_POLYGON);
        count++;
    }
    if (opaque_modifier) {
        kmiDeviceExtension.lists_used |= LIST_BIT(KM_OPAQUE_MODIFIER);
        count++;
    }
    if (translucent) {
        kmiDeviceExtension.lists_used |= LIST_BIT(KM_TRANS_POLYGON);
        count++;
    }
    if (translucent_modifier) {
        kmiDeviceExtension.lists_used |= LIST_BIT(KM_TRANS_MODIFIER);
        count++;
    }
    if (punchthrough) {
        kmiDeviceExtension.lists_used |= LIST_BIT(KM_PUNCHTHROUGH_POLYGON);
        count++;
    }
    return count;
}

/* the options word kmiSetTAEnvironment takes for lists of these sizes. it
 * holds the TA_OPTIONS_KEPT bits of ta_options, OPB_DOWNWARD and each list's
 * block size code. direct is 1 when the lists go straight to the tile
 * accelerator.
 *
 * on a chip with KMI_CAP_TWO_ENTRIES, kmiGetPackOBPParam also sets
 * kmiDeviceExtension.dummy_translucent. that is 1 when the opaque modifier,
 * translucent and punch-through lists all take blocks, and 0 otherwise */
KMDWORD kmiGetPackOBPParam(KMDWORD opaque, KMDWORD opaque_modifier,
                           KMDWORD translucent, KMDWORD translucent_modifier,
                           KMDWORD punchthrough, KMDWORD direct)
{
    KMDWORD opb_words[4] = {0, 8, 16, 32};
    KMDWORD options = kmiDeviceExtension.ta_options & TA_OPTIONS_KEPT;
    KMDWORD opaque_opb;
    KMDWORD opaque_modifier_opb;
    KMDWORD translucent_opb;
    KMDWORD translucent_modifier_opb;
    KMDWORD punchthrough_opb;

    opaque_opb = opaque_modifier_opb = translucent_opb =
        translucent_modifier_opb = punchthrough_opb = OPB_NONE;
    if (opaque_modifier) {
        opaque_modifier_opb = OPB_8;
    }
    if (translucent_modifier) {
        translucent_modifier_opb = OPB_8;
    }
    if (punchthrough) {
        punchthrough_opb = OPB_16;
    }
    if (direct == 1) {
        if (opaque) {
            opaque_opb = OPB_16;
        }
        if (translucent) {
            translucent_opb = OPB_16;
        }
    } else {
        if (opaque) {
            opaque_opb = OPB_32;
        }
        if (translucent) {
            translucent_opb = OPB_32;
        }
        if (opaque && translucent) {
            if (opaque < translucent) {
                opaque_opb = OPB_16;
            } else {
                translucent_opb = OPB_16;
            }
        }
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V) {
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_OPAQUE) {
            opaque_opb = OPB_32;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER) {
            opaque_modifier_opb = OPB_16;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_TRANS) {
            translucent_opb = OPB_32;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER) {
            translucent_modifier_opb = OPB_16;
        }
        if (kmiDeviceExtension.vertex_buffer_model ==
            KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH) {
            punchthrough_opb = OPB_32;
        }
    }
    options |= OPB_FIELD(opaque_opb, KM_OPAQUE_POLYGON) |
               OPB_FIELD(opaque_modifier_opb, KM_OPAQUE_MODIFIER) |
               OPB_FIELD(translucent_opb, KM_TRANS_POLYGON) |
               OPB_FIELD(translucent_modifier_opb, KM_TRANS_MODIFIER) |
               OPB_FIELD(punchthrough_opb, KM_PUNCHTHROUGH_POLYGON) |
               OPB_DOWNWARD;
    if (kmiDeviceExtension.capabilities & KMI_CAP_TWO_ENTRIES) {
        kmiDeviceExtension.dummy_translucent =
            opaque_modifier_opb && translucent_opb && punchthrough_opb;
    }
    return options;
}

/* open each list lists_used marks with a polygon header of its ListType, in
 * each of bank_count banks. the header_words entry of each list opened becomes
 * LIST_HEADER_WORDS. under KM_LATENCYMODEL_2V, the list a NOBUF model sends
 * unbuffered isn't opened */
void kmiCopyDummyGlobalData(KMDWORD bank_count)
{
    KMDWORD header[LIST_HEADER_WORDS] = {
        PCW_POLYGON | (KM_OPAQUE_POLYGON << PCW_LIST_SHIFT),
        0,
        HEADER_TSP,
        0,
        0xffffffff,
        0xffffffff,
        0xffffffff,
        0xffffffff};
    KMDWORD i;
    struct kmi_list_bases *unused = kmi_list_bases;

    if (kmiDeviceExtension.lists_used & LIST_BIT(KM_OPAQUE_POLYGON)) {
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            kmiDeviceExtension.vertex_buffer_model !=
                KM_VERTEXBUFMODEL_NOBUF_OPAQUE) {
            for (i = 0; i < bank_count; i++) {
                kmiMemCopy4(kmi_list_bases[i].opaque, header, sizeof(header));
            }
            header_words[KM_OPAQUE_POLYGON] = LIST_HEADER_WORDS;
        }
    }
    if (kmiDeviceExtension.lists_used & LIST_BIT(KM_OPAQUE_MODIFIER)) {
        header[0] = PCW_POLYGON | (KM_OPAQUE_MODIFIER << PCW_LIST_SHIFT);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            kmiDeviceExtension.vertex_buffer_model !=
                KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER) {
            for (i = 0; i < bank_count; i++) {
                kmiMemCopy4(kmi_list_bases[i].opaque_modifier, header,
                            sizeof(header));
            }
            header_words[KM_OPAQUE_MODIFIER] = LIST_HEADER_WORDS;
        }
    }
    if (kmiDeviceExtension.lists_used & LIST_BIT(KM_TRANS_POLYGON)) {
        header[0] = PCW_POLYGON | (KM_TRANS_POLYGON << PCW_LIST_SHIFT);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            kmiDeviceExtension.vertex_buffer_model !=
                KM_VERTEXBUFMODEL_NOBUF_TRANS) {
            for (i = 0; i < bank_count; i++) {
                kmiMemCopy4(kmi_list_bases[i].translucent, header,
                            sizeof(header));
            }
            header_words[KM_TRANS_POLYGON] = LIST_HEADER_WORDS;
        }
    }
    if (kmiDeviceExtension.lists_used & LIST_BIT(KM_TRANS_MODIFIER)) {
        header[0] = PCW_POLYGON | (KM_TRANS_MODIFIER << PCW_LIST_SHIFT);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            kmiDeviceExtension.vertex_buffer_model !=
                KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER) {
            for (i = 0; i < bank_count; i++) {
                kmiMemCopy4(kmi_list_bases[i].translucent_modifier, header,
                            sizeof(header));
            }
            header_words[KM_TRANS_MODIFIER] = LIST_HEADER_WORDS;
        }
    }
    if (kmiDeviceExtension.lists_used & LIST_BIT(KM_PUNCHTHROUGH_POLYGON)) {
        header[0] = PCW_POLYGON | (KM_PUNCHTHROUGH_POLYGON << PCW_LIST_SHIFT);
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V ||
            kmiDeviceExtension.vertex_buffer_model !=
                KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH) {
            for (i = 0; i < bank_count; i++) {
                kmiMemCopy4(kmi_list_bases[i].punchthrough, header,
                            sizeof(header));
            }
            header_words[KM_PUNCHTHROUGH_POLYGON] = LIST_HEADER_WORDS;
        }
    }
}

/* size kmiSystemConfig.region_opb_size for options as kmiGetPackOBPParam packs
 * them. each tile takes a region array entry. it also takes an object pointer
 * block for each list, of the size the list's code gives. a chip with
 * KMI_CAP_TWO_ENTRIES takes every tile twice, or four times while
 * dummy_translucent is set */
void kmiGetNativeRegOBPSize(KMDWORD options)
{
    KMDWORD opaque_opb;
    KMDWORD opaque_modifier_opb;
    KMDWORD translucent_opb;
    KMDWORD translucent_modifier_opb;
    KMDWORD punchthrough_opb;
    KMDWORD tiles;
    KMDWORD opb_words[4] = {0, 8, 16, 32};

    opaque_opb = OPB_CODE(options, KM_OPAQUE_POLYGON);
    opaque_modifier_opb = OPB_CODE(options, KM_OPAQUE_MODIFIER);
    translucent_opb = OPB_CODE(options, KM_TRANS_POLYGON);
    translucent_modifier_opb = OPB_CODE(options, KM_TRANS_MODIFIER);
    punchthrough_opb = OPB_CODE(options, KM_PUNCHTHROUGH_POLYGON);
    tiles = kmiDeviceExtension.tiles_x * kmiDeviceExtension.tiles_y;
    if (kmiDeviceExtension.capabilities & KMI_CAP_TWO_ENTRIES) {
        if (kmiDeviceExtension.dummy_translucent) {
            tiles *= 4;
        } else {
            tiles *= 2;
        }
    }
    kmiSystemConfig.region_opb_size =
        (((opb_words[opaque_opb] + opb_words[opaque_modifier_opb] +
           opb_words[translucent_opb] + opb_words[translucent_modifier_opb] +
           opb_words[punchthrough_opb]) *
          4) +
         REGION_ENTRY_BYTES) *
        tiles;
}

/* lay the lists out in bank_count banks, setting kmi_list_bases and
 * list_limit. the sizes count words, and list_limit counts bytes. a bank holds
 * the lists in ListType order. each takes its size and LIST_SPARE_WORDS,
 * padded to a multiple of 8 words. bank 0 starts at vertex_base rounded up to
 * 32 bytes, and bank 1 where bank 0 ends.
 *
 * a list of size 0 has a null base. under KM_LATENCYMODEL_2V, the list a NOBUF
 * model sends unbuffered has TA_INPUT as its base. words goes unread. it
 * returns KMSTATUS_SUCCESS */
KMSTATUS kmiGetVertexBasePointer(KMDWORD opaque, KMDWORD opaque_modifier,
                                 KMDWORD translucent,
                                 KMDWORD translucent_modifier,
                                 KMDWORD punchthrough, KMDWORD words,
                                 KMDWORD bank_count)
{
    long base[2];
    long used = 0;
    KMDWORD bank;

    kmiDeviceExtension.list_limit[KM_OPAQUE_POLYGON] = opaque * 4;
    kmiDeviceExtension.list_limit[KM_OPAQUE_MODIFIER] = opaque_modifier * 4;
    kmiDeviceExtension.list_limit[KM_TRANS_POLYGON] = translucent * 4;
    kmiDeviceExtension.list_limit[KM_TRANS_MODIFIER] = translucent_modifier * 4;
    kmiDeviceExtension.list_limit[KM_PUNCHTHROUGH_POLYGON] = punchthrough * 4;
    base[0] = kmiDeviceExtension.vertex_base;
    for (bank = 0; bank < bank_count; bank++) {
        if (base[bank] & 31) {
            base[bank] = (base[bank] + 31) & ~31UL;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&
            kmiDeviceExtension.vertex_buffer_model ==
                KM_VERTEXBUFMODEL_NOBUF_OPAQUE) {
            kmi_list_bases[bank].opaque = (PKMDWORD)TA_INPUT;
        } else if (opaque > 0) {
            kmi_list_bases[bank].opaque = (PKMDWORD)base[bank] + used;
            used = used + opaque;
            used += LIST_SPARE_WORDS + 7;
            used &= ~7UL;
        } else {
            kmi_list_bases[bank].opaque = 0;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&
            kmiDeviceExtension.vertex_buffer_model ==
                KM_VERTEXBUFMODEL_NOBUF_OPAQUE_MODIFIER) {
            kmi_list_bases[bank].opaque_modifier = (PKMDWORD)TA_INPUT;
        } else if (opaque_modifier > 0) {
            kmi_list_bases[bank].opaque_modifier = (PKMDWORD)base[bank] + used;
            used = used + opaque_modifier;
            used += LIST_SPARE_WORDS + 7;
            used &= ~7UL;
        } else {
            kmi_list_bases[bank].opaque_modifier = 0;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&
            kmiDeviceExtension.vertex_buffer_model ==
                KM_VERTEXBUFMODEL_NOBUF_TRANS) {
            kmi_list_bases[bank].translucent = (PKMDWORD)TA_INPUT;
        } else if (translucent > 0) {
            kmi_list_bases[bank].translucent = (PKMDWORD)base[bank] + used;
            used = used + translucent;
            used += LIST_SPARE_WORDS + 7;
            used &= ~7UL;
        } else {
            kmi_list_bases[bank].translucent = 0;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&
            kmiDeviceExtension.vertex_buffer_model ==
                KM_VERTEXBUFMODEL_NOBUF_TRANS_MODIFIER) {
            kmi_list_bases[bank].translucent_modifier = (PKMDWORD)TA_INPUT;
        } else if (translucent_modifier > 0) {
            kmi_list_bases[bank].translucent_modifier =
                (PKMDWORD)base[bank] + used;
            used = used + translucent_modifier;
            used += LIST_SPARE_WORDS + 7;
            used &= ~7UL;
        } else {
            kmi_list_bases[bank].translucent_modifier = 0;
        }
        if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V &&
            kmiDeviceExtension.vertex_buffer_model ==
                KM_VERTEXBUFMODEL_NOBUF_PUNCH_THROUGH) {
            kmi_list_bases[bank].punchthrough = (PKMDWORD)TA_INPUT;
        } else if (punchthrough > 0) {
            kmi_list_bases[bank].punchthrough = (PKMDWORD)base[bank] + used;
            used = used + punchthrough;
            used += LIST_SPARE_WORDS + 7;
            used &= ~7UL;
        } else {
            kmi_list_bases[bank].punchthrough = 0;
        }
        base[1] = base[0] + (used * 4);
        used = 0;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmiAllocSysConfig(KMDWORD buffer_mode)
{
    KMSTATUS status;
    KMDWORD i;
    KMDWORD count = 2;
    KMDWORD bank;

    do {
    } while (0);
    if (buffer_mode == KMI_BUFFERS_VERTEX) {
        status = kmCreateVertexBuffer(
            kmiSystemConfig.buffer, kmiSystemConfig.opaque,
            kmiSystemConfig.opaque_modifier, kmiSystemConfig.translucent,
            kmiSystemConfig.translucent_modifier);
        if (status) {
            return status;
        }
    }
    if (buffer_mode == KMI_BUFFERS_TA) {
        status = kmCreateTABuffer(kmiSystemConfig.buffer,
                                  kmiSystemConfig.ta_buffer_size);
        if (status) {
            return status;
        }
    }
    if (kmiSystemConfig.request[0].surface ==
        kmiSystemConfig.request[1].surface) {
        count = 1;
    }
    for (i = 0; i < count; i++) {
        do {
            status = kmCreateFrameBufferSurface(
                kmiSystemConfig.request[i].surface,
                kmiSystemConfig.request[i].width,
                kmiSystemConfig.request[i].height, kmiSystemConfig.strip_buffer,
                kmiSystemConfig.request[i].clear);
            if (status) {
                return status;
            }
        } while (0);
    }
    status = kmActivateFrameBuffer(kmiSystemConfig.front, kmiSystemConfig.back,
                                   kmiSystemConfig.strip_buffer,
                                   kmiSystemConfig.wait_vsync);
    if (status) {
        return status;
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_2V ||
        direct_mode == 1) {
        kmiDeviceExtension.ta_slot = kmiDeviceExtension.write_slot;
        kmiDeviceExtension.slot_state[kmiDeviceExtension.write_slot] =
            SLOT_FILLING;
        kmiDeviceExtension.flip_pending = 1;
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
    return status;
}

KMDWORD kmiAddSysConfigFlag(KMDWORD flag)
{
    config_flags |= flag;
    return config_flags;
}

KMDWORD kmiSetSysConfigFlag(KMDWORD flag)
{
    config_flags = flag;
    return config_flags;
}

KMDWORD kmiGetSysConfigFlag(void)
{
    return config_flags;
}

void kmiDiscardRenderPipeline(void)
{
    kmiDeviceExtension.slot_state[0] = SLOT_FILLING;
    kmiDeviceExtension.slot_state[1] = SLOT_FREE;
    kmiDeviceExtension.slot_state[2] = SLOT_FREE;
    kmiDeviceExtension.slot_state[3] = SLOT_FREE;
    kmiDeviceExtension.write_slot = 0;
    kmiDeviceExtension.render_slot = 0;
    kmiDeviceExtension.ta_slot = 0;
    kmiDeviceExtension.vsync_count = 0;
    while (kmiDeviceExtension.render_busy) {
        RUN_WAIT_VSYNC();
        if (kmiDeviceExtension.vsync_count > BUSY_TIMEOUT) {
            break;
        }
    }
    if (kmiDeviceExtension.latency_model == KM_LATENCYMODEL_3V) {
        kmiDeviceExtension.vsync_count = 0;
        while (kmiDeviceExtension.ta_busy) {
            RUN_WAIT_VSYNC();
            if (kmiDeviceExtension.vsync_count > BUSY_TIMEOUT) {
                break;
            }
        }
    }
    kmiDeviceExtension.ta_busy = 0;
    kmiDeviceExtension.render_busy = 0;
}
