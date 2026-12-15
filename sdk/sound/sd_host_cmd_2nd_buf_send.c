#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdHostCmd2ndBufSend(void)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct sd_host_cmd_buf *buf;
    struct sd_host_cmd_entry *entry;
    Sint32 mask;
    Sint32 max;
    Sint32 num;
    Sint32 sent;
    Sint32 i;
    Uint8 stat;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    buf = &sdgWrkPtr->host_cmd;
    max = buf->queue_max;
    num = buf->queue_num;
    if (max == 0) {
        goto exit;
    }
    sdSndMemReadUint8(sdgWrkPtr->stat_adr, &stat);
    if (stat != 0 || buf->sending == TRUE) {
        result = SDE_ERR_DRV_BUSY;
        goto exit;
    }
    /* @bug only the end of a batch's transfer sets sending FALSE again, and
     * a failure from here on returns without starting one. sending then
     * stays TRUE, and every later send returns SDE_ERR_DRV_BUSY. no command
     * reaches the driver after that, so sdDrvFinish's wait for the driver to
     * finish never ends */
    buf->sending = TRUE;
    sent = 0;
    for (i = 0; i < max; i++) {
        entry = &buf->queue[buf->queue_read++];
        if (buf->queue_read == max) {
            buf->queue_read = 0;
        }
        if (entry->valid == TRUE) {
            result = sdHostCmdPrimBufSet(entry);
            if (result != SDE_ERR_NOTHING) {
                goto exit;
            }
            sent++;
            if (sent == SD_HOST_CMD_SEND_MAX || sent == num) {
                break;
            }
        }
    }
    result = sdHostCmdPrimBufFlush();
    if (result != SDE_ERR_NOTHING) {
        goto exit;
    }
exit:
    set_imask(mask);
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdHostCmd2ndBufSend, result);
    }
    return result;
}
