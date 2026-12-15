#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdHostCmdServer(void)
{
    Sint32 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr != NULL && sdgExistSndDrv == TRUE) {
        if (sdgWrkPtr->host_cmd.queue_num > 0) {
            sdHostCmd2ndBufSend();
        }
    }
    set_imask(mask);
    return SDE_ERR_NOTHING;
}
