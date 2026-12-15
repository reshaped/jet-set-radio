#ifndef JGR_CRASH_H
#define JGR_CRASH_H

#include <sg_xpt.h>

/* have Timer 1 check each second that rendered pictures still show and
 * vertical blanks still come. when either stops long enough, it draws the
 * HANG screen */
void crash_watch_start(void);
void crash_watch_stop(void);
/* draw the crash screen for an exception or interrupt with no handler of its
 * own. it never returns. syIntChkDump passes the code and what
 * syIntBrkRteRte pushed */
_Noreturn void crash_interrupt(Uint16 code, const Uint32 *saved);

#endif
