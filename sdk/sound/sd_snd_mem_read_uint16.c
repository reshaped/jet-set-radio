#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdSndMemReadUint16(Sint32 address, Uint16 *value)
{
    Uint32 long_address;
    Uint32 byte;
    union sd_snd_mem_long data;

    /* @bug the test against SD_SND_MEM_SIZE is signed. a negative address
     * passes it, and sdSndMemReadUint32 reaches below sound memory. in the
     * port the test is unsigned, and a negative address reads nothing */
#ifdef NONMATCHING
    if ((Uint32)address < SD_SND_MEM_SIZE) {
#else
    if (address < SD_SND_MEM_SIZE) {
#endif
        long_address = address;
        byte = long_address & SD_SND_MEM_BYTE_BITS;
        long_address &= ~SD_SND_MEM_BYTE_BITS;
        sdSndMemReadUint32(long_address, &data.whole);
        *value = data.halves[byte >> 1];
    }
    return SDE_ERR_NOTHING;
}
