#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>
#include <string.h>

void *sdgPrimBufPtr;

SDE_ERR sdHostCmdPrimBufInit(void *buf)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 mask;
    Sint32 i;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    } else {
        sdgPrimBufPtr = buf;
        sdgWrkPtr->host_cmd.batch = buf;
        sdgWrkPtr->host_cmd.batch_num = 0;
        memset(sdgWrkPtr->host_cmd.batch, SD_WORK_FILL,
               SD_BATCH_MAX * sizeof(struct sd_driver_cmd));
        for (i = 0; i < SD_BATCH_MAX; i++) {
            sdgWrkPtr->host_cmd.batch[i].cmd = 0;
        }
        if ((result = sdMemBlkCreate(&sdgWrkPtr->batch_blk)) !=
            SDE_ERR_NOTHING) {
            goto exit;
        }
    }
exit:
    set_imask(mask);
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdHostCmdPrimBufInit, result);
    }
    return result;
}
