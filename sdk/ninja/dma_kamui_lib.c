/* Kamui's DMA into the tile accelerator's address space, on the SH-4's DMA
 * channel 2. requests wait in two queues of eight slots, and one queued
 * transfer runs at a time. at each transfer's end, the interrupt handler calls
 * kmiExecuteDMAChain to start the next. kmiCh2DMAtoTA starts a transfer outside
 * the queues */
#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>

/* the SH-4's registers for DMA channel 2: its source, destination, transfer
 * count and control. DMAOR is the operation register of all its DMA channels */
#define SAR2 (*(volatile KMDWORD *)0xffa00020)
#define DAR2 (*(volatile KMDWORD *)0xffa00024)
#define DMATCR2 (*(volatile KMDWORD *)0xffa00028)
#define CHCR2 (*(volatile KMDWORD *)0xffa0002c)
#define DMAOR (*(volatile KMDWORD *)0xffa00040)
/* the store queue address control registers. bits 2 to 4 of each hold bits 26
 * to 28 of the addresses its queue writes to. QACR_AREA shifts an address's
 * bits there */
#define QACR0 (*(volatile KMDWORD *)0xff000038)
#define QACR1 (*(volatile KMDWORD *)0xff00003c)
#define QACR_AREA(address) ((address) >> 24)
/* channel 2's registers on the system bus: the target in the tile
 * accelerator's address space, the length in bytes, and the start register */
#define CH2_DMA_TARGET (*(volatile KMDWORD *)0xa05f6800)
#define CH2_DMA_LENGTH (*(volatile KMDWORD *)0xa05f6804)
#define CH2_DMA_START (*(volatile KMDWORD *)0xa05f6808)
/* CH2_TEXTURE_BUS selects the bus by which channel 2 reaches texture memory.
 * TEXTURE_BUS_64BIT is its value for the 64-bit bus */
#define CH2_TEXTURE_BUS (*(volatile KMDWORD *)0xa05f6884)
#define TEXTURE_BUS_64BIT 0
/* the video chip's soft reset register */
#define SOFT_RESET (*(volatile KMDWORD *)0xa05f8008)

#define DMAOR_ENABLE 0x1 /* the master enable of every channel */
#define DMAOR_CH2_FIRST 0x200 /* priority to channel 2, then 0, 1 and 3 */
#define DMAOR_ON_DEMAND 0x8000 /* on-demand data transfer mode */

#define CHCR_ENABLE 0x1
#define CHCR_TRANSFER_END 0x2
#define CHCR_32_BYTES 0x40 /* 32 bytes at a time, the unit DMATCR2 counts */
#define CHCR_BURST 0x80 /* burst mode, rather than cycle steal */
#define CHCR_TO_BUS 0x200 /* memory to the system bus, at its request */
#define CHCR_SOURCE_UP 0x1000 /* a source address that increments */
#define CONTROL_CYCLE_STEAL (CHCR_TO_BUS | CHCR_32_BYTES | CHCR_ENABLE)
#define CONTROL_BURST (CONTROL_CYCLE_STEAL | CHCR_BURST)

/* the request queues, each a ring of SLOTS slots. SLOTS must be a power of 2:
 * a slot index wraps by a mask of SLOTS - 1 */
#define QUEUES 2
#define SLOTS 8

/* the tile accelerator's polygon input, as a DMA target */
#define TA_INPUT 0x10000000UL

/* the interrupt mask kmiDMAtoTARequest queues a request under. it holds off
 * Kamui's interrupt handler, on level 6, and kmiExecuteDMAChain with it. a
 * caller at IMASK_ALL is lowered to it for the call */
#define IMASK_QUEUE 14

/* a slot's state holds the flags its request was made with, and DMA_WAITING or
 * DMA_RUNNING while the request waits or runs. a slot with neither is free. the
 * second queue's slots hold DMA_SECOND_QUEUE even while free */
#define DMA_WAITING 1
#define DMA_RUNNING 2
#define DMA_BUSY (DMA_WAITING | DMA_RUNNING)

struct dma_request {
    KMDWORD handle;
    KMDWORD source;
    KMDWORD unk_08;
    KMDWORD target;
    KMDWORD unk_10;
    KMDWORD length;
    /* the interrupt handler clears DMA_BUSY, through kmiExecuteDMAChain,
     * while kmiWaitForFinishDMA polls kmiQueryFinishDMA for it */
    KMDWORD state;
    KMDWORD unk_1c;
};

static struct dma_request requests[QUEUES][SLOTS];
static KMDWORD fill_slot[QUEUES]; /* the slot each queue's next request takes */
static KMDWORD next_handle;
static KMDWORD start_slot[QUEUES]; /* the slot each queue starts next */
/* the slot and queue of the request started last. no queued transfer is
 * running while that slot is free */
static KMDWORD started_slot;
static KMDWORD started_queue;

#define STARTED_REQUEST (requests[started_queue][started_slot])

void kmiInitializeDMA(void)
{
    KMDWORD i;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    KMDWORD control;

    /* CHCR_TRANSFER_END clears only when a write of 0 to it follows a read of
     * CHCR2 */
    control = CHCR2;
    SAR2 = 0;
    DAR2 = 0;
    DMATCR2 = 0;
    CHCR2 = (CONTROL_BURST | CHCR_SOURCE_UP) & ~CHCR_ENABLE;
    DMAOR = DMAOR_ON_DEMAND | DMAOR_CH2_FIRST | DMAOR_ENABLE;
    CH2_TEXTURE_BUS = TEXTURE_BUS_64BIT;
    QACR0 = QACR_AREA(TA_INPUT);
    QACR1 = QACR_AREA(TA_INPUT);
    fill_slot[0] = 0;
    fill_slot[1] = 0;
    start_slot[0] = 0;
    start_slot[1] = 0;
    next_handle = 0;
    /* no request has started yet. the one recorded as started last is the
     * second queue's last, which the loop below frees */
    started_slot = SLOTS - 1;
    started_queue = 1;
    for (i = 0; i < SLOTS; i++) {
        requests[0][i].state = 0;
        requests[1][i].state = DMA_SECOND_QUEUE;
    }
}

KMINT32 kmiDMAHazardReset(void)
{
    KMDWORD i;
    KMDWORD control;

    CH2_DMA_START = 0;
    SOFT_RESET = RESET_TA;
    SOFT_RESET = 0;
    while (CH2_DMA_START != 0) {
    }
    control = CHCR2;
    CHCR2 = control & ~CHCR_ENABLE;
    SOFT_RESET = RESET_TA;
    SOFT_RESET = 0;
    fill_slot[0] = 0;
    fill_slot[1] = 0;
    start_slot[0] = 0;
    start_slot[1] = 0;
    next_handle = 0;
    started_slot = SLOTS - 1;
    /* @bug started_queue becomes 7, where kmiInitializeDMA sets 1. until a
     * queued transfer starts, STARTED_REQUEST is requests[7][7]. its state is
     * the word 0x7f8 bytes into requests, past this file's bss.
     * kmiDMAtoTARequest starts no transfer while either of that word's
     * DMA_BUSY bits is set. kmiExecuteDMAChain clears both */
    started_queue = 7;
    for (i = 0; i < SLOTS; i++) {
        requests[0][i].state = 0;
        requests[1][i].state = DMA_SECOND_QUEUE;
    }
    return 0;
}

KMSTATUS kmiDMAtoTARequest(KMDWORD target, const KMDWORD *source,
                           KMDWORD length, KMDWORD flags, KMDWORD **handle)
{
    int mask;
    KMDWORD queue;
    KMDWORD slot;
    KMDWORD address;
    KMDWORD control;
    KMSTATUS status;

    mask = get_imask();
    set_imask(IMASK_QUEUE);
    if (length == 0) {
        set_imask(mask);
        return DMA_EMPTY;
    }
    status = DMA_QUEUE_FULL;
    queue = (flags & DMA_SECOND_QUEUE) / DMA_SECOND_QUEUE;
    address = (KMDWORD)source;
    slot = fill_slot[queue];
    if (!(requests[queue][slot].state & DMA_BUSY)) {
        if (address & (TRANSFER_UNIT - 1)) {
            address += TRANSFER_UNIT - 1;
            address &= ~(TRANSFER_UNIT - 1);
        }
        if (length & (TRANSFER_UNIT - 1)) {
            length += TRANSFER_UNIT - 1;
            length &= ~(TRANSFER_UNIT - 1);
        }
        requests[queue][slot].handle = next_handle;
        requests[queue][slot].source = address;
        requests[queue][slot].target = target;
        requests[queue][slot].length = length;
        requests[queue][slot].state = flags;
        requests[queue][slot].state |= DMA_WAITING;
        *handle = &requests[queue][slot].handle;
        status = DMA_QUEUED;
        fill_slot[queue] = (fill_slot[queue] + 1) & (SLOTS - 1);
        next_handle++;
    }
    if (status == DMA_QUEUE_FULL) {
        set_imask(mask);
        return status;
    }
    if (!(STARTED_REQUEST.state & DMA_BUSY)) {
        if ((requests[queue][slot].state & DMA_BUSY) == DMA_WAITING) {
            requests[queue][slot].state =
                (requests[queue][slot].state & ~DMA_BUSY) | DMA_RUNNING;
            SAR2 = requests[queue][slot].source;
            DAR2 = (requests[queue][slot].target - TA_INPUT) * 2;
            DMATCR2 = length / TRANSFER_UNIT;
            control = CONTROL_CYCLE_STEAL;
            if (!(requests[queue][slot].state & DMA_CYCLE_STEAL)) {
                control = CONTROL_BURST;
            }
            if (requests[queue][slot].state & DMA_SOURCE_UP) {
                control |= CHCR_SOURCE_UP;
            } else {
            }
            CHCR2 = control;
            CH2_DMA_TARGET = requests[queue][slot].target;
            CH2_DMA_LENGTH = requests[queue][slot].length;
            CH2_DMA_START = 1;
            started_slot = slot;
            started_queue = queue;
            start_slot[queue] = (start_slot[queue] + 1) & (SLOTS - 1);
        }
    }
    set_imask(mask);
    return status;
}

KMBOOLEAN kmiExecuteDMAChain(void)
{
    KMDWORD queue;
    KMDWORD slot;
    KMDWORD control;
    KMBOOLEAN started;

    STARTED_REQUEST.state = STARTED_REQUEST.state & ~DMA_BUSY;
    started = FALSE;
    for (queue = 0; queue < QUEUES; queue++) {
        slot = start_slot[queue];
        if ((requests[queue][slot].state & DMA_BUSY) == DMA_WAITING) {
            requests[queue][slot].state =
                (requests[queue][slot].state & ~DMA_BUSY) | DMA_RUNNING;
            SAR2 = requests[queue][slot].source;
            DAR2 = (requests[queue][slot].target - TA_INPUT) * 2;
            DMATCR2 = requests[queue][slot].length / TRANSFER_UNIT;
            control = CONTROL_CYCLE_STEAL;
            if (!(requests[queue][slot].state & DMA_CYCLE_STEAL)) {
                control = CONTROL_BURST;
            }
            if (requests[queue][slot].state & DMA_SOURCE_UP) {
                control |= CHCR_SOURCE_UP;
            } else {
            }
            CHCR2 = control;
            CH2_DMA_TARGET = requests[queue][slot].target;
            CH2_DMA_LENGTH = requests[queue][slot].length;
            CH2_DMA_START = 1;
            started_slot = slot;
            started_queue = queue;
            start_slot[queue] = (start_slot[queue] + 1) & (SLOTS - 1);
            started = TRUE;
            break;
        }
    }
    return started;
}

KMBOOLEAN kmiQueryFinishDMA(KMDWORD handle)
{
    KMDWORD queue;
    KMDWORD slot;

    for (queue = 0; queue < QUEUES; queue++) {
        for (slot = 0; slot < SLOTS; slot++) {
            if (requests[queue][slot].handle == handle) {
                if (requests[queue][slot].state & DMA_BUSY) {
                    return FALSE;
                }
            }
        }
    }
    return TRUE;
}

KMBOOLEAN kmiWaitForFinishDMA(KMDWORD handle)
{
    while (kmiQueryFinishDMA(handle) != TRUE) {
    }
    return TRUE;
}

/* send length bytes from source to the tile accelerator's polygon input, in
 * burst mode, outside the queues. length rounds up to a multiple of
 * TRANSFER_UNIT. unlike kmiDMAtoTARequest, the call doesn't align source up.
 * channel 2 must be idle. it returns TRUE once the transfer starts, though its
 * return type is KMSTATUS. for a length of 0, it returns FALSE and starts
 * nothing. it still writes SAR2, DAR2, DMATCR2 and CHCR2 */
KMSTATUS kmiCh2DMAtoTA(const KMDWORD *source, KMDWORD length)
{
    length = (length + TRANSFER_UNIT - 1) & ~(TRANSFER_UNIT - 1);
    SAR2 = (KMDWORD)source;
    DAR2 = 0;
    DMATCR2 = length / TRANSFER_UNIT;
    CHCR2 = CONTROL_BURST | CHCR_SOURCE_UP;
    if (length != 0) {
        CH2_DMA_TARGET = TA_INPUT;
        CH2_DMA_LENGTH = length;
        CH2_DMA_START = 1;
        return TRUE;
    }
    return FALSE;
}
