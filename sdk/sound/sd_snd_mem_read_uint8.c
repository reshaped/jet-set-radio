#include <sd_work.h>
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdSndMemReadUint8(Sint32 address, Uint8 *value)
{
    Uint32 byte;
    union sd_snd_mem_long data;

    /* @bug the test against SD_SND_MEM_SIZE is signed in every build. a
     * negative address passes it, and sdSndMemReadUint32 reaches below sound
     * memory. in the port that call reads nothing for it, and *value gets
     * an uninitialized byte of data */
    if (address < SD_SND_MEM_SIZE) {
        byte = address & SD_SND_MEM_BYTE_BITS;
        address &= ~SD_SND_MEM_BYTE_BITS;
        sdSndMemReadUint32(address, &data.whole);
        *value = data.bytes[byte];
    }
    return SDE_ERR_NOTHING;
}
