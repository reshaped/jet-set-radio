#include <sd_work.h>
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdSndMemWriteUint8(Sint32 address, Uint8 value)
{
    Sint32 long_address;
    Sint32 byte;
    union sd_snd_mem_long data;

    /* @bug the test against SD_SND_MEM_SIZE is signed in every build. a
     * negative address passes it, and sdSndMemReadUint32 and
     * sdSndMemWriteUint32 reach below sound memory. in the port both do
     * nothing for it */
    if (address < SD_SND_MEM_SIZE) {
        long_address = address;
        byte = long_address & SD_SND_MEM_BYTE_BITS;
        long_address &= ~SD_SND_MEM_BYTE_BITS;
        sdSndMemReadUint32(long_address, &data.whole);
        data.bytes[byte] = value;
        sdSndMemWriteUint32(long_address, data.whole);
    }
    return SDE_ERR_NOTHING;
}
