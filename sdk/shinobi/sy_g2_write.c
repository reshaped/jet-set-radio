/* G2 bus write, with G2 DMA suspended and the FIFOs drained */
#include <machine.h>
#include <sg_syg2.h>
#include <sy_g2_work.h>
#include <sg_xpt.h>

/* syG2Write waits for both FIFOs to empty before its first write, then
 * again every WRITES_PER_WAIT writes. WRITES_PER_WAIT must be a power of 2:
 * the loops mask i with WRITES_PER_WAIT - 1 */
#define WRITES_PER_WAIT 8

SYE_G2_ERR syG2Write(void *buf_ptr, void *g2_adr, SYE_G2_DATA_WIDTH data_width,
                     Sint32 data_num, SYE_G2_ADR_MODE src_mode,
                     SYE_G2_ADR_MODE dst_mode)
{
    Sint32 src_step;
    Sint32 dst_step;
    int i;
    Sint32 mask;

#ifdef NONMATCHING
    /* hold each address fixed if the caller supplies an unknown mode */
    src_step = 0;
    dst_step = 0;
    mask = 0;
#endif
    /* under KATANA_R10, interrupts are masked before the two address-mode
     * switches. otherwise they are masked after them */
#ifdef KATANA_R10
    if (sygG2WrkPtr->mask_interrupts == true) {
        mask = get_imask();
        set_imask(IMASK_ALL);
    }
#endif

    /* @bug a mode other than the three SYE_G2_ADR_MODE values leaves its
     * step uninitialized */
    switch (src_mode) {
    case SYE_G2_ADR_MODE_FIX:
        src_step = 0;
        break;
    case SYE_G2_ADR_MODE_ADD:
        src_step = 1;
        break;
    case SYE_G2_ADR_MODE_SUB:
        src_step = -1;
        break;
    }
    switch (dst_mode) {
    case SYE_G2_ADR_MODE_FIX:
        dst_step = 0;
        break;
    case SYE_G2_ADR_MODE_ADD:
        dst_step = 1;
        break;
    case SYE_G2_ADR_MODE_SUB:
        dst_step = -1;
        break;
    }

#ifndef KATANA_R10
    if (sygG2WrkPtr->mask_interrupts == true) {
        mask = get_imask();
        set_imask(IMASK_ALL);
    }
#endif
    syG2DmaSuspendAll();
    syG2FifoWaitEmpty();

    /* the port writes through a volatile dst. its compiler then keeps every
     * write to the bus, each once and in order */
    switch (data_width) {
    case SYE_G2_DATA_WIDTH_8BIT: {
#ifdef NONMATCHING
        volatile Uint8 *dst = g2_adr;
#else
        Uint8 *dst = g2_adr;
#endif
        Uint8 *src = buf_ptr;

        for (i = 0; i < data_num; i++) {
            if ((i & (WRITES_PER_WAIT - 1)) == 0) {
                syG2FifoWaitEmpty();
                syG2AicaFifoWaitEmpty();
            }
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    case SYE_G2_DATA_WIDTH_16BIT: {
#ifdef NONMATCHING
        volatile Uint16 *dst = g2_adr;
#else
        Uint16 *dst = g2_adr;
#endif
        Uint16 *src = buf_ptr;

        for (i = 0; i < data_num; i++) {
            if ((i & (WRITES_PER_WAIT - 1)) == 0) {
                syG2FifoWaitEmpty();
                syG2AicaFifoWaitEmpty();
            }
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    case SYE_G2_DATA_WIDTH_32BIT: {
#ifdef NONMATCHING
        volatile Uint32 *dst = g2_adr;
#else
        Uint32 *dst = g2_adr;
#endif
        Uint32 *src = buf_ptr;

        for (i = 0; i < data_num; i++) {
            if ((i & (WRITES_PER_WAIT - 1)) == 0) {
                syG2FifoWaitEmpty();
                syG2AicaFifoWaitEmpty();
            }
            *dst = *src;
            src += src_step;
            dst += dst_step;
        }
        break;
    }
    }

    syG2DmaResumeAll();
    if (sygG2WrkPtr->mask_interrupts == true) {
        set_imask(mask);
    }
    return SYE_G2_ERR_NOTHING;
}
