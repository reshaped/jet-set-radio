/* the single-unit vibration calls of sg_pdvib.h */
#include <kaede.h>
#include <sg_pdvib.h>
#include <sg_xpt.h>

/* the unit these calls drive */
#define UNIT 1

/* UNIT at zero power */
static const PDS_VIBPARAM vib_stop = {UNIT, 0, 0, 0, 0, {0, 0, 0}};

Sint32 pdVibMxIsReady(Uint32 port)
{
    return pdVibIsReady(port);
}

Sint32 pdVibMxSetStopTime(Uint32 port, Uint32 time)
{
    Uint32 word;
    Uint8 *byte;
    Sint32 err;

    if (!pdVibMxIsReady(port)) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    /* pdVibSetStopTime's block for UNIT alone, one word: the mask of units,
     * high byte first, then the time */
    word = 0;
    byte = (Uint8 *)&word;
    *byte++ = 0;
    *byte++ = 1 << UNIT;
    *byte++ = time;
    err = kdSetBlockWrite(port, KDD_FUNC_VIBRATION, 0, 0, 0, &word, 1);
    if (err < 0) {
        return PDD_VIBERR_BUSY;
    }
    return PDD_VIBERR_OK;
}

Sint32 pdVibMxStart(Uint32 port, const PDS_VIBPARAM *param)
{
    if (!pdVibMxIsReady(port)) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    return pdVibStart(port, param, 1);
}

Sint32 pdVibMxStop(Uint32 port)
{
    if (!pdVibMxIsReady(port)) {
        return PDD_VIBERR_NO_VIBRATOR;
    }
    return pdVibStart(port, &vib_stop, 1);
}
