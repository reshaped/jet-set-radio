#ifndef JET_SYSTEM_H
#define JET_SYSTEM_H

/* the display the video cable and the console call for: CABLE_VGA or
 * CABLE_PAL (display.h), or 0 for NTSC. a VGA cable outranks the console's
 * broadcast standard. the original game reads only the result's low byte,
 * so it declares an unsigned char */
#if defined(NONMATCHING) || defined(JGR_SELECTOR)
int syCblCheck(void);
#else
unsigned char syCblCheck(void);
#endif

/* start the hardware, the heap, Ninja, the controllers and the GD-ROM file
 * system. mode, frame and count go to njInitSystem. gdFsInit's tray open and
 * unit attention errors exit to the boot ROM. any other error retries it */
void sbInitSystem(int mode, int frame, int count);
/* shut down what sbInitSystem started, and leave interrupts masked. the
 * selector's build keeps its heap */
void sbExitSystem(void);
/* return to the boot ROM's menu. the game and the selector run sbExitSystem
 * before each call */
void syBtExit(void);

#endif
