#include <sd_work.h>
#include <sg_sd.h>
#include <sg_syg2.h>
#include <sg_xpt.h>

SDE_ERR sdSndMemWriteSint32(Sint32 address, Sint32 value)
{
    SDE_ERR result = SDE_ERR_NOTHING;

    /* @bug the test against SD_SND_MEM_SIZE is signed. a negative address
     * passes it, and the transfer reaches below sound memory. in the port
     * the test is unsigned, and a negative address does nothing */
    if (address & SD_SND_MEM_BYTE_BITS) {
        result = SDE_ERR_SND_MEM_ADR_ERR;
#ifdef NONMATCHING
    } else if ((Uint32)address < SD_SND_MEM_SIZE) {
#else
    } else if (address < SD_SND_MEM_SIZE) {
#endif
        syG2Write(&value, (void *)(SD_SND_MEM_BASE + address),
                  SYE_G2_DATA_WIDTH_32BIT, 1, SYE_G2_ADR_MODE_FIX,
                  SYE_G2_ADR_MODE_FIX);
    }
    return result;
}
