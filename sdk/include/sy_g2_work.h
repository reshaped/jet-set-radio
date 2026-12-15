/* the G2 bus library's internals, which its members share */
#ifndef SY_G2_WORK_H
#define SY_G2_WORK_H
#include <sg_chain.h>
#include <sg_syg2.h>
#include <sg_xpt.h>

/* how many DMA channels the bus has: one for each SYE_G2_DMA_TYPE */
#define SY_G2_DMA_NUM 4

/* a DMA channel's registers. syG2DmaTrigger loads the first five from the
 * channel's record */
struct sy_g2_dma_regs {
    Uint32 g2_adr;
    Uint32 root_bus_adr;
    Uint32 sz;
    Uint32 dir;
    Uint32 mode;
    Uint32 enable;
    Uint32 start;
    Uint32 suspend;
};
/* every channel's registers, by type */
struct sy_g2_regs {
    struct sy_g2_dma_regs dma[SY_G2_DMA_NUM];
};

/* the masks syG2DmaSetPrm applies to a transfer. each address keeps its
 * SY_G2_DMA_ADR_BITS, a physical address cut down to a multiple of 32. sz
 * keeps its SY_G2_DMA_SZ_BITS, a multiple of 32, and gains
 * SY_G2_DMA_SZ_UNK_31. syG2DmaTrigger writes back from the cache as many
 * bytes as sz's SY_G2_DMA_SZ_BYTES count, which leave that bit out. dir
 * keeps its SY_G2_DMA_DIR_BITS */
#define SY_G2_DMA_ADR_BITS 0x1fffffe0
#define SY_G2_DMA_SZ_BITS 0x01ffffe0
#define SY_G2_DMA_SZ_UNK_31 0x80000000
#define SY_G2_DMA_SZ_BYTES 0x7fffffe0
#define SY_G2_DMA_DIR_BITS 0x1
/* a channel's mode bits. syG2DmaSetPrm sets SY_G2_DMA_MODE_TRANSFER_CTL for
 * a transfer_ctl of TRUE, and SY_G2_DMA_MODE_SUSPEND for a suspend_mode of
 * TRUE. syG2DmaTrigger adds its SYE_G2_DMA_TRIGGER, bit 1.
 * SY_G2_DMA_MODE_BITS are the three */
#define SY_G2_DMA_MODE_TRANSFER_CTL 0x1
#define SY_G2_DMA_MODE_SUSPEND 0x4
#define SY_G2_DMA_MODE_BITS 0x7

/* a DMA channel's record, which its handle points to. g2_adr to mode hold
 * the transfer syG2DmaSetPrm set, which syG2DmaTrigger loads into the
 * channel's registers. no call reads unk_18, end_chain, running or ended */
struct sy_g2_dma {
    SYE_G2_DMA_TYPE type; /* the record's index in the work's dma */
    Uint32 g2_adr;
    Uint32 root_bus_adr;
    Uint32 sz;
    Uint32 dir;
    Uint32 mode;
    Sint32 unk_18; /* 3, from syG2SysInit, syG2DmaReset or syG2DmaOpen */
    /* what syG2DmaEndIntrruptHandler calls, with its argument, or null */
    SYE_G2_CALLBACK_FUNC callback;
    void *callback_1st_arg;
    /* the number syChainAddHandler gave syG2DmaEndIntrruptHandler on the
     * channel's end interrupt */
    SYCHAIN end_chain;
    Bool open; /* TRUE from syG2DmaOpen until syG2DmaClose */
    /* TRUE from syG2DmaTrigger until the transfer's end */
    Bool running;
    /* TRUE from the transfer's end until the next syG2DmaSetPrm */
    Bool ended;
};

/* the library's work, which sygG2WrkPtr points to */
struct sy_g2_work {
    volatile struct sy_g2_regs *regs;
    struct sy_g2_dma dma[SY_G2_DMA_NUM]; /* each channel's record, by type */
    /* whether syG2Read and syG2Write mask every interrupt while they run.
     * syG2SysInit sets it TRUE, and no call clears it */
    Bool mask_interrupts;
    Uint32 unk_d8;
    /* how many transfers syG2DmaTrigger has started on each channel, and
     * how many times syG2DmaEndIntrruptHandler has run for each */
    Uint32 transfers_started[SY_G2_DMA_NUM];
    Uint32 transfers_ended[SY_G2_DMA_NUM];
    Uint32 unk_fc[SY_G2_DMA_NUM];
    /* how many waits syG2FifoWaitEmpty has ended, and how many
     * syG2AicaFifoWaitEmpty has */
    Uint32 fifo_waits;
    Uint32 aica_fifo_waits;
};
/* syG2SysInit lays the work out in sygG2WrkImg. the work starts at the
 * first multiple of SY_G2_WORK_ALIGN at or after the array's start */
#define SY_G2_WORK_ALIGN 32

/* nothing expands SY_G2_AICA_FIRST or SY_G2_AICA_LAST */
#define SY_G2_AICA_FIRST 0x00700000
#define SY_G2_AICA_LAST 0x01000000

/* the system bus's FIFO status register, through P2. a FIFO's bit reads 0
 * while the FIFO is empty. SY_G2_FIFO_AICA is the sound chip's bit, and
 * SY_G2_FIFO_G2 the G2 bus's */
#define SY_G2_FIFO_STATUS (*(volatile Uint32 *)0xa05f688c)
#define SY_G2_FIFO_AICA 0x01
#define SY_G2_FIFO_G2 0x10

/* the work, or null before syG2SysInit */
extern struct sy_g2_work *sygG2WrkPtr;
/* a string that names the library's version and build time */
extern const char *sygG2Build;
/* the bytes syG2SysInit lays the work out in */
extern Uint8 sygG2WrkImg[sizeof(struct sy_g2_work) + SY_G2_WORK_ALIGN];
/* TRUE from syG2DmaSuspendAll until syG2DmaResumeAll */
extern Uint32 sygG2DmaSuspendAll;

/* reset the work's record for dma's type: closed, with no transfer and no
 * callback. then disable that channel. every interrupt is masked while it
 * runs. it returns SYE_G2_ERR_NOTHING */
SYE_G2_ERR syG2DmaReset(struct sy_g2_dma *dma);
/* set the bus's DMA protection register to the megabytes that hold first and
 * last. syG2DmaProtect keeps the word written. every interrupt is masked while
 * it runs. it returns SYE_G2_ERR_NOTHING */
SYE_G2_ERR syG2DmaSetProtect(Uint32 first, Uint32 last);

#endif
