/* the hardware's start and shutdown */
#ifndef SG_SYHW_H
#define SG_SYHW_H

/* syHwInit gives the system bus's registers their idle values. then it
 * starts the interrupts, the store queues, the caches and the timer.
 * syHwInit2 starts the interrupt chains and the G2 bus library. syHwFinish
 * stops the store queues and turns the caches off */
void syHwInit(void);
void syHwInit2(void);
void syHwFinish(void);

#endif
