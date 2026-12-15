/* the console's broadcast standard, and the display it and the video cable
 * call for */
#include <sg_xpt.h>
#include <shinobi.h>

/* the byte of kbCfgGetId's record that holds the broadcast standard.
 * BROADCAST_DIGIT gives the ASCII digit it holds for each SYE_CBL_BROADCAST */
#define ID_BROADCAST 12
#define BROADCAST_DIGIT(broadcast) ('0' + (broadcast))

SYE_CBL_BROADCAST syCblCheckBroadcast(void)
{
    Sint8 *record;
    SYE_CBL_BROADCAST broadcast;

    kbCfgIni(0);
    record = (Sint8 *)kbCfgGetId();
    switch (record[ID_BROADCAST]) {
    case BROADCAST_DIGIT(SYE_CBL_BROADCAST_PAL):
        broadcast = SYE_CBL_BROADCAST_PAL;
        break;
    case BROADCAST_DIGIT(SYE_CBL_BROADCAST_PALM):
        broadcast = SYE_CBL_BROADCAST_PALM;
        break;
    case BROADCAST_DIGIT(SYE_CBL_BROADCAST_PALN):
        broadcast = SYE_CBL_BROADCAST_PALN;
        break;
    case BROADCAST_DIGIT(SYE_CBL_BROADCAST_NTSC):
    default:
        broadcast = SYE_CBL_BROADCAST_NTSC;
        break;
    }
    return broadcast;
}

SYE_CBL syCblCheck(void)
{
    SYE_CBL_CABLE cable;
    SYE_CBL_BROADCAST broadcast;

    cable = syCblCheckCable();
    broadcast = syCblCheckBroadcast();
    if (cable == SYE_CBL_CABLE_VGA) {
        return SYE_CBL_VGA;
    }
    switch (broadcast) {
    case SYE_CBL_BROADCAST_PAL:
    case SYE_CBL_BROADCAST_PALN:
        return SYE_CBL_PAL;
    case SYE_CBL_BROADCAST_PALM:
    case SYE_CBL_BROADCAST_NTSC:
    default:
        return SYE_CBL_NTSC;
    }
}
