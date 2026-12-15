#include <sg_syg2.h>
#include <sy_g2_work.h>
#include <sg_xpt.h>

SYE_G2_ERR syG2DmaResumeAll(void)
{
    int i;
    SYG2DMA handle;

    for (i = 0; i < SY_G2_DMA_NUM; i++) {
        handle = (SYG2DMA)&sygG2WrkPtr->dma[i];
        syG2DmaResume(handle);
    }
    sygG2DmaSuspendAll = false;
    return SYE_G2_ERR_NOTHING;
}
