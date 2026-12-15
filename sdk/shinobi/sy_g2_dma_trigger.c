#include <machine.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <sy_g2_work.h>

SYE_G2_ERR syG2DmaTrigger(SYG2DMA handle, SYE_G2_DMA_TRIGGER triger_mode)
{
    struct sy_g2_dma *dma;
    SYE_G2_ERR result = SYE_G2_ERR_NOTHING;
    Sint32 mask;
    volatile struct sy_g2_dma_regs *regs;
    Bool busy;
    void *ptr;
    Uint32 adr;

    mask = get_imask();
    set_imask(IMASK_ALL);
    dma = (struct sy_g2_dma *)handle;
    regs = (volatile struct sy_g2_dma_regs *)&sygG2WrkPtr->regs->dma[dma->type]
               .g2_adr;
    syG2DmaIsBusy(handle, &busy);
    if (busy == TRUE) {
        result = SYE_G2_ERR_DMA_BUSY;
    } else {
        adr = dma->root_bus_adr;
        ptr = (void *)((adr & PHYSICAL) | P2);
        syCacheOCWB(ptr, dma->sz & SY_G2_DMA_SZ_BYTES);
        regs->enable = 0;
        regs->g2_adr = dma->g2_adr;
        regs->root_bus_adr = dma->root_bus_adr;
        regs->sz = dma->sz;
        regs->dir = dma->dir;
        regs->mode = dma->mode | (triger_mode == SYE_G2_DMA_TRIGGER_CPU
                                      ? SYE_G2_DMA_TRIGGER_CPU
                                      : SYE_G2_DMA_TRIGGER_INT);
        regs->enable = 1;
        dma->running = TRUE;
        sygG2WrkPtr->transfers_started[dma->type]++;
        regs->start = 1;
    }
    set_imask(mask);
    return result;
}
