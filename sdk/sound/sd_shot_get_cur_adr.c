#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdShotGetCurAdr(SDSHOT handle, Sint32 *cur_smp_adr)
{
    SDE_ERR result = SDE_ERR_NOTHING;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    if (cur_smp_adr == NULL) {
        result = SDE_ERR_NOTHING;
        goto exit;
    }
    *cur_smp_adr = 0;
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdShotGetCurAdr, result);
    }
    return result;
}
