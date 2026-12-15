#include <machine.h>
#include <sg_syg2.h>
#include <sy_g2_work.h>
#include <sg_xpt.h>

SYE_G2_ERR syG2DmaOpen(SYG2DMA *handle, SYE_G2_DMA_TYPE type)
{
    SYE_G2_ERR err = SYE_G2_ERR_NOTHING;
    struct sy_g2_dma *channel;
    Sint32 mask;

    /* under KATANA_R10, interrupts stay masked across the test of
     * channel->open too. otherwise they are masked only while the channel is
     * set up */
#ifdef KATANA_R10
    mask = get_imask();
    set_imask(IMASK_ALL);
#endif
    channel = &sygG2WrkPtr->dma[type];
    if (channel->open == true) {
        err = SYE_G2_ERR_DMA_ALREADY_OPEN;
    } else {
#ifndef KATANA_R10
        mask = get_imask();
        set_imask(IMASK_ALL);
#endif
        sygG2WrkPtr->dma[channel->type].type = channel->type;
        sygG2WrkPtr->dma[channel->type].open = false;
        sygG2WrkPtr->dma[channel->type].running = false;
        sygG2WrkPtr->dma[channel->type].ended = false;
        sygG2WrkPtr->dma[channel->type].g2_adr = 0;
        sygG2WrkPtr->dma[channel->type].root_bus_adr = 0;
        sygG2WrkPtr->dma[channel->type].sz = 0;
        sygG2WrkPtr->dma[channel->type].dir = 0;
        sygG2WrkPtr->dma[channel->type].mode = 0;
        sygG2WrkPtr->dma[channel->type].unk_18 = 3;
        sygG2WrkPtr->dma[channel->type].callback = NULL;
        sygG2WrkPtr->dma[channel->type].callback_1st_arg = NULL;
        channel->open = true;
        *handle = (SYG2DMA)channel;
#ifndef KATANA_R10
        set_imask(mask);
#endif
    }
#ifdef KATANA_R10
    set_imask(mask);
#endif
    return err;
}
