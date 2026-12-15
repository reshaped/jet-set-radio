#include <machine.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>
#include <string.h>

struct sd_memblk_queue_entry *sdgMemBlkQueueBufPtr;
Sint32 sdgMemBlkQueueBufNum;
struct sd_memblk_queue *sdgMemBlkQueueDbPtr;

/* an entry that holds no block */
static struct sd_memblk_queue_entry memblk_queue_empty = {NULL, NULL};

SDE_ERR sdMemBlkQueueInit(struct sd_memblk_queue_entry *queue, Sint32 num)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 mask;
    Sint32 i;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (sdgWrkPtr == NULL) {
        result = SDE_ERR_NO_INIT;
    } else {
        sdgWrkPtr->blk_queue.entries = queue;
        sdgWrkPtr->blk_queue.max = num;
        sdgWrkPtr->blk_queue.write = 0;
        sdgWrkPtr->blk_queue.read = 0;
        sdgWrkPtr->blk_queue.num = 0;
        sdgMemBlkQueueDbPtr = &sdgWrkPtr->blk_queue;
        sdgMemBlkQueueBufPtr = queue;
        sdgMemBlkQueueBufNum = num;
        memset(sdgWrkPtr->blk_queue.entries, SD_WORK_FILL,
               num * sizeof(struct sd_memblk_queue_entry));
        for (i = 0; i < num; i++) {
            sdgWrkPtr->blk_queue.entries[i] = memblk_queue_empty;
        }
    }
    set_imask(mask);
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMemBlkQueueInit, result);
    }
    return result;
}
