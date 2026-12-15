/* ADX's critical sections, which nest. the outermost lock sets the interrupt
 * mask to IMASK_ALL, and its unlock restores the mask the lock found */
#include <machine.h>
#include <sg_xpt.h>
#include <sofdec.h>

/* the depth of nested locks, and the interrupt mask from before the
 * outermost. nothing guards the depth. an unlock with no lock held leaves it
 * at -1, as adx_tlk2.c's failed starts do. from then until ADXCRS_Init, a lock
 * with none held masks nothing and leaves the depth at 0 */
Sint32 adxcrs_lvl = 0;
Sint32 adxcrs_msk = 0;

void ADXCRS_Init(void)
{
    adxcrs_lvl = 0;
}

void ADXCRS_Lock(void)
{
    if (adxcrs_lvl == 0) {
        Sint32 mask = get_imask();
        set_imask(IMASK_ALL);
        adxcrs_msk = mask;
    }
    adxcrs_lvl++;
}

void ADXCRS_Unlock(void)
{
    adxcrs_lvl--;
    if (adxcrs_lvl == 0) {
        set_imask(adxcrs_msk);
    }
}
