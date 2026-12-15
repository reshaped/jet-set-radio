#define KAMUI_111
#include <ninja/kmsrvice_kamui_lib.c>

/* set whether kmiInitPAL, kmiInitNTSC and kmiInitVGA wait for the scan line
 * to return to 0. with enabled TRUE they don't. any other value lets them
 * wait, on a chip with KMI_CAP_SYNC_STATUS. it returns KMSTATUS_SUCCESS */
KMSTATUS kmfSetNoWaitVSyncAtDisplayModeChange(KMBOOLEAN enabled)
{
    kmiDeviceExtension.no_wait_vsync = enabled;
    return KMSTATUS_SUCCESS;
}
