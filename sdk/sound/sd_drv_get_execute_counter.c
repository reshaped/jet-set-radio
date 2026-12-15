#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* what the call stores in *count_num before it reads the driver's count.
 * it stays there while no driver runs, and where the read stores nothing */
#define NO_COUNT 0xffffffff

SDE_ERR sdDrvGetExecuteCounter(Uint32 *count_num)
{
    SDE_ERR result = SDE_ERR_NOTHING;

    if (count_num == NULL) {
        result = SDE_ERR_PTR_NULL;
        goto exit;
    } else {
        *count_num = NO_COUNT;
        if (sdgWrkPtr == NULL || sdgExistSndDrv != TRUE) {
            result = SDE_ERR_NO_INIT;
            *count_num = NO_COUNT;
        } else {
            sdSndMemReadUint32(sdgWrkPtr->stat_adr + SD_DRV_COUNTER_AT,
                               count_num);
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvGetExecuteCounter, result);
    }
    return result;
}
