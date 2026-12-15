#include <sg_syg2.h>
#include <sg_xpt.h>
#include <sy_g2_work.h>

SYE_G2_ERR syG2FifoIsEmpty(Bool *flg)
{
    *flg = (SY_G2_FIFO_STATUS & SY_G2_FIFO_G2) ? FALSE : TRUE;
    return SYE_G2_ERR_NOTHING;
}
