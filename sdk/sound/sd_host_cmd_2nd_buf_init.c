#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>
#include <string.h>

/* the time of an entry that holds no command */
#define NO_TIME 0xffffffff

/* the library exports the two globals below, though no header declares
 * either */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* an empty entry of the command queue */
struct sd_host_cmd_entry sdgHostCmd2ndDefault = {FALSE, NO_TIME, {0, {0}}, {0}};

/* the buf of the last sdHostCmd2ndBufInit. nothing reads it */
struct sd_host_cmd_entry *sdg2ndHostCmdBufPtr;
/* NOLINTEND(misc-use-internal-linkage) */

SDE_ERR sdHostCmd2ndBufInit(struct sd_host_cmd_entry *buf, const Sint32 num)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Uint32 i;

    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
    } else {
        sdgWrkPtr->host_cmd.queue = buf;
        sdgWrkPtr->host_cmd.queue_max = num;
        sdgWrkPtr->host_cmd.queue_num = 0;
        sdgWrkPtr->host_cmd.queue_read = 0;
        sdgWrkPtr->host_cmd.queue_write = 0;
        sdgWrkPtr->host_cmd.sending = FALSE;
        sdg2ndHostCmdBufPtr = buf;
        memset(buf, 0, num * sizeof(struct sd_host_cmd_entry));
        for (i = 0; i < (Uint32)num; i++) {
            sdgWrkPtr->host_cmd.queue[i] = sdgHostCmd2ndDefault;
        }
    }
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdHostCmd2ndBufInit, result);
    }
    return result;
}
