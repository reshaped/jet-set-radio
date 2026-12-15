#include <sd_work.h>
#include <sg_sd.h>

void *sdgErrApi = NULL;
SDE_ERR sdgErrResult = SDE_ERR_NOTHING;

void sdSysErrTrap(void *api, SDE_ERR err)
{
    sdgErrApi = api;
    sdgErrResult = err;
    /* @bug sdgWrkPtr goes untested. a call that finds the library not
     * started reports SDE_ERR_NO_INIT here. the read below is then through a
     * null pointer */
    if (sdgWrkPtr->err_callback != NULL) {
        sdgWrkPtr->err_callback(api, err, NULL);
    }
}
