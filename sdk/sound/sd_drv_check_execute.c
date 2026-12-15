#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

/* the sound processor's vectors fill the first VECTORS_SIZE bytes of sound
 * memory. OPCODE_MASK selects an ARM instruction's condition, opcode and
 * link bits. OPCODE_BRANCH gives them for a branch that is always taken and
 * doesn't link */
#define VECTORS_SIZE 32
#define OPCODE_MASK 0xff000000
#define OPCODE_BRANCH 0xea000000

SDE_ERR sdDrvCheckExecute(void)
{
    SDE_ERR result = SDE_ERR_NOTHING;
    Sint32 address;
    Uint32 vector;

    if (sdgWrkPtr == NULL || sdgExistSndDrv != TRUE) {
        result = SDE_ERR_NO_INIT;
        goto exit;
    }
    for (address = 0; address < VECTORS_SIZE; address += sizeof(vector)) {
        sdSndMemReadUint32(address, &vector);
        if ((vector & OPCODE_MASK) != OPCODE_BRANCH) {
            result = SDE_ERR_DRV_PROBLEM;
            goto exit;
        }
    }
exit:
    if (result != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdDrvCheckExecute, result);
    }
    return result;
}
