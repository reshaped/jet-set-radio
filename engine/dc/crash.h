#ifndef JGR_CRASH_H
#define JGR_CRASH_H

#include <sg_xpt.h>

/* have Timer 1 check each second that rendered pictures still show and
 * vertical blanks still come. when either stops long enough, it draws the
 * HANG screen */
void crash_watch_start(void);
void crash_watch_stop(void);
/* Preserve the last drive failure after the stream closes. */
void crash_disc_error(int error, int detail, unsigned fad);
_Noreturn void crash_archive(const char *name, int error);
_Noreturn void crash_task_heap(unsigned id, unsigned bytes, unsigned total,
                               unsigned largest);
_Noreturn void crash_collision_heap(unsigned kind, unsigned bytes,
                                    unsigned total, unsigned largest);
/* Report a wedged DMA channel during masked-IRQ TA reset. */
_Noreturn void crash_dma_stuck(Uint32 source, Uint32 remaining, Uint32 control);
/* draw the crash screen for an exception or interrupt with no handler of its
 * own. it never returns. syIntChkDump passes the code and what
 * syIntBrkRteRte pushed */
_Noreturn void crash_interrupt(Uint16 code, const Uint32 *saved);

#endif
