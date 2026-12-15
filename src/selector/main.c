#include "system/display.h"
#include "sound/driver.h"
#include "archives/gdrom.h"
#include "selector.h"
#include "system/system.h"
#include "archives/read_list.h"

/* GS_FORCE_APP_EXIT is gsExec's result when the transfer record's exec hook
 * returns nonzero, as sdk/shinobi/ginsu.c names it. DRIVE_POLL_INTERVAL is the
 * ticks between main's requests for the drive's status */
enum { GS_FORCE_APP_EXIT = 14, DRIVE_POLL_INTERVAL = 30 };

int gsInit(void);
int gsExec(void);
int gsExitTo(const char *program, const char *directory, int track);

const char *selector_programs[] = {"jet_pal.bin", "jet.bin", 0};

void selector_vsync(void)
{
    sdSysServer();
}

void init_selector_audio(void)
{
    load_selector_driver("MANATEE.DRV", "NEWMAP.MLT");
    load_selector_bank("SYS_SE.MSB", SMSB, 0);
    load_selector_bank("SYS_SE.MPB", SMPB, 0);
    sdMidiOpenPort(&selector_midi);
}

void shutdown_selector_audio(void)
{
    sdMidiClosePort(selector_midi);
    sdSysFinish();
}

void main(void)
{
    selector_finished = 0;
    selector_interrupted = 0;
    selector_choice = PAL_50;
    gsInit();
    init_selector();
    if (syCblCheck() == CABLE_PAL) {
        gdFsChangeDir("JetMenu");
        init_selector_audio();
        njSetVSyncFunction(selector_vsync);
        for (;;) {
            if (gsExec() == GS_FORCE_APP_EXIT || selector_interrupted ||
                selector_finished) {
                break;
            }
            if (selector_frame() < 0) {
                break;
            }
            njWaitVSync();
            if (selector_frames++ % DRIVE_POLL_INTERVAL == 0) {
                gdFsReqDrvStat();
            }
            if (gdFsGetDrvStat() == GD_DRIVE_OPEN) {
                selector_finished = 1;
            }
        }
        shutdown_selector_audio();
    } else {
        /* any display but PAL skips the menu and runs jet.bin */
        selector_choice = PAL_60;
    }
    shutdown_selector();
    if (!selector_finished) {
        gsExitTo(selector_programs[selector_choice], "..", 0);
    }
    syBtExit();
}
