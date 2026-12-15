#include <sd_work.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdMoveSndMemToWrkMem(Sint32 snd_mem_adr, void *wrk_mem_ptr, Sint32 size)
{
    SDE_ERR result = SDE_ERR_NOTHING;

    if (((Uint32)wrk_mem_ptr & SD_SND_MEM_BYTE_BITS) != 0 ||
        (size & SD_SND_MEM_BYTE_BITS) != 0) {
        result = SDE_ERR_UNKNOW_NUM;
    } else {
        sdgG2LibResult =
            syG2Read((void *)(SD_SND_MEM_BASE + snd_mem_adr), wrk_mem_ptr,
                     SYE_G2_DATA_WIDTH_32BIT, (size + 3) / 4,
                     SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
    }
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMoveSndMemToWrkMem, result);
    }
    return result;
}
