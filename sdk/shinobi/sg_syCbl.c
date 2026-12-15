/* the cable in the video connector, read from two pins of the CPU's port A */
#include <sg_xpt.h>
#include <shinobi.h>

/* the CPU's port A data register. its bits 8 and 9 read the video
 * connector's two cable pins. CABLE_SHIFT brings them down to an
 * SYE_CBL_CABLE */
#define PORT_A_DATA (*(Uint16 *)0xff800030)
#define CABLE_PINS 0x0300
#define CABLE_SHIFT 8

char *const sygCblBuild = "\nsyCbl Ver 1.10 Build:Apr 27 1999 13:54:09\n";

/* return PORT_A_DATA's two cable pins, still in bits 8 and 9 */
Uint32 syCblCheckCableType(void);

SYE_CBL_CABLE syCblCheckCable(void)
{
    SYE_CBL_CABLE cable;

    cable = (SYE_CBL_CABLE)((syCblCheckCableType() >> CABLE_SHIFT) &
                            (CABLE_PINS >> CABLE_SHIFT));
    return cable;
}

Uint32 syCblCheckCableType(void)
{
    Uint16 pins;

    pins = PORT_A_DATA;
    return pins & CABLE_PINS;
}
