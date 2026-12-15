/* the console settings, which syBtCfgSet copies between kbCfgGetId's record
 * and a flash packet */
#include <sg_xpt.h>
#include <shinobi.h>

#define CFG_PART 2
#define CFG_PACKET 5
#define SETTINGS_OFFSET 16
#define SETTINGS_BYTES 8
/* the SYD_BT_CFGWRT_ bits are permit's low five, and TM's is bit 4 */
#define PERMIT_BITS 5
#define TM_BIT 4

/* under KATANA_R10, syBtCfggBuild is an array that holds the string.
 * otherwise it is a pointer to the string */
#ifdef KATANA_R10
const char syBtCfggBuild[] = "\nsyBtCfg Ver 1.03 Build:Apr 26 1999 14:36:52\n";
#else
const char *syBtCfggBuild = "\nsyBtCfg Ver 1.03 Build:Apr 26 1999 14:36:52\n";
#endif

Sint32 syBtCfgSet(Sint32 permit, void *work)
{
    char packet[FMD_DATA_BYTES];
    char *settings;
    Sint32 result;
    Sint32 status;

    result = fmMngInit(CFG_PART, work);
    if (result == FMD_BAD_HEADER) {
        Sint32 error = fmMngFormat(FMD_WRITABLE);
        if (error != 0) {
            return SYD_BT_CFG_ERR;
        }
    } else if (result != 0) {
        return SYD_BT_CFG_ERR;
    }
    result = fmMngRead(CFG_PACKET, packet);
    if (result != 0) {
        return SYD_BT_CFG_ERR;
    }
    while ((status = fmMngExecServer()) == FMD_STAT_RUNNING) {
    }
    if (status != FMD_STAT_COMPLETE) {
        return SYD_BT_CFG_ERR;
    }

    goto find_settings;
find_settings:
    settings = (char *)kbCfgGetId() + SETTINGS_OFFSET;
    goto copy;
copy:
    if (permit == SYD_BT_CFGINI) {
        char *from = packet;
        Sint32 count;
        for (count = 0; count < SETTINGS_BYTES; count++) {
            *settings = *from;
            ++from;
            ++settings;
        }
    } else {
        char *to = packet + (SETTINGS_BYTES - 1);
        Sint32 bit;
        settings += SETTINGS_BYTES - 1;
        for (bit = 0; bit < PERMIT_BITS; bit++) {
            if (permit & 1) {
                *to = *settings;
                if (bit == TM_BIT) {
                    *--to = *--settings;
                    *--to = *--settings;
                    *--to = *--settings;
                }
            }
            permit = permit >> 1;
            /* with TM's bit set, to reaches packet[0], and this step puts it
             * one byte before packet. C leaves that pointer undefined, so the
             * step subtracts from the address as an integer */
            to = (char *)((Uint32)to - 1);
            --settings;
        }
        goto write;
    write:
        result = fmMngWrite(CFG_PACKET, packet);
        if (result != 0) {
            return SYD_BT_CFG_ERR;
        }
        while ((status = fmMngExecServer()) == FMD_STAT_RUNNING) {
        }
        if (status != FMD_STAT_COMPLETE) {
            return SYD_BT_CFG_ERR;
        }
    }
    return SYD_BT_CFG_OK;
}
