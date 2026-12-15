#include "archives/gdrom.h"
#include "system.h"
#include "interrupt.h"
#ifdef DREAMCAST
#include "cache.h"
#include "crash.h"
#endif

void syRtcFinish(void);
void pdExitPeripheral(void);
void njExitSystem(void);
void syMallocFinish(void);
void syHwFinish(void);

void sbExitSystem(void)
{
#ifdef DREAMCAST
    crash_watch_stop();
    cache_reset();
#endif
    gdFsFinish();
    syRtcFinish();
    pdExitPeripheral();
    njExitSystem();
#ifndef JGR_SELECTOR
    syMallocFinish();
#endif
    syHwFinish();
    set_imask(IMASK_ALL);
}
