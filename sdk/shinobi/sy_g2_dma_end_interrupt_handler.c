#include <machine.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <sy_g2_work.h>

/* the system bus's normal interrupt status register, through P2. writing 1
 * to a bit clears it. bit INT_DMA_END + type flags the end of a transfer on
 * the channel of that type */
#define INT_STATUS (*(volatile Uint32 *)0xa05f6900)
#define INT_DMA_END 15

void syG2DmaEndIntrruptHandler(void *arg)
{
    Sint32 mask;
    struct sy_g2_dma *dma;
    volatile struct sy_g2_dma_regs *regs;
    volatile Uint32
        status; /* NOLINT(clang-diagnostic-unused-but-set-variable) */

    mask = get_imask();
    set_imask(IMASK_ALL);
    dma = arg;
    regs = &sygG2WrkPtr->regs->dma[dma->type];
    regs->enable = 0;
    dma->running = FALSE;
    dma->ended = TRUE;
    sygG2WrkPtr->transfers_ended[dma->type]++;
    INT_STATUS = 1 << (dma->type + INT_DMA_END);
    /* nothing tests the values read back. each read returns only once the
     * clear above has reached INT_STATUS */
    status = INT_STATUS;
    status = INT_STATUS;
    if (dma->callback != NULL) {
        dma->callback(dma->callback_1st_arg);
    }
    set_imask(mask);
}
