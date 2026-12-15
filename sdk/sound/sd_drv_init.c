#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* the header a sound driver's data opens with. size counts every byte of
 * the data, the header's included */
struct drv_header {
    Uint32 tag;
    Uint32 unk_04;
    Sint32 size;
    Uint32 unk_0c;
    Uint8 ver;
    Uint8 unk_11[0xf];
};
#define DRV_VER 2
/* the execute count sdDrvInit waits for the driver to reach, before it
 * waits for the driver's stat */
#define COUNTER_MIN 10

SDE_ERR sdDrvInit(SDMEMBLK handle)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    struct drv_header *header = NULL;
    Uint32 counter;
    Uint32 stat;
    SD_MEMBLK_CALLBACK_FUNC callback;
    void *arg;

    if (handle == NULL) {
        result = SDE_ERR_HANDLE_NULL;
        goto exit;
    }
    *&header = (struct drv_header *)((struct sd_memblk *)handle)->set_ptr;
    if (header->tag != SDE_DATA_TYPE_DRV) {
        result = SDE_ERR_DATA_ILLEGAL_TYPE;
        goto exit;
    }
    if (header->ver != DRV_VER) {
        result = SDE_ERR_DRV_ILLEGAL_VER;
        goto exit;
    }
    sdArm7ResetKeep();
    sdSndMemClear();
    sdMemBlkSetRealUsePrm(handle, header + 1,
                          header->size - sizeof(struct drv_header),
                          SDD_MEMBLK_SYNC_FUNC, NULL);
    sdMemBlkTransfer(handle, 0);
    sdDrvGetInfo();
    sdArm7ResetRel();
    sdgExistSndDrv = TRUE;
    do {
        sdDrvGetExecuteCounter(&counter);
    } while (counter == SD_SND_MEM_FILL);
    do {
        sdDrvGetExecuteCounter(&counter);
    } while (counter < COUNTER_MIN);
    do {
        sdSndMemReadUint32(SD_DRV_INFO_ADR(sdgWrkPtr->drv_info_adr, stat),
                           &stat);
    } while (stat != SD_DRV_STAT_EXEC);
    *&callback = ((struct sd_memblk *)handle)->set_callback;
    *&arg = (void *)((struct sd_memblk *)handle)->set_arg;
    sdMemBlkSetRealUseCallback(handle, callback, arg);
    sdMemBlkExecuteCallback(handle);
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvInit, result);
    }
    return result;
}
