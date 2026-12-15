/* the address checker's report, which syIntBrkRteRte, the default handler,
 * prints over a serial port */
#ifndef SY_INT_CHK_H
#define SY_INT_CHK_H

#include <sg_xpt.h>

/* the serial interfaces syIntAdrChk_init can pick */
#define CHECK_SCIF 0
#define CHECK_SCI 1

/* the hardware registers the report prints, by address. the SDK spells the
 * name adress */
extern const Uint32 sygIntAdrChk_adress[];

/* print the address checker's report from frame, the registers that
 * syIntBrkRteRte and the master saved. it prints only for code 0x300, 0x340,
 * 0x380 or 0x3c0, and ignores any other. it then waits until
 * syIntAdrChk_getchar returns '\r', writes code to EXPEVT and stops the
 * serial interface. under DREAMCAST, every code goes to crash_interrupt
 * instead */
void syIntChkDump(Uint16 code, Uint32 *frame);
/* print label, then count words of the frame syIntChkDump is printing, from
 * word first, in hex */
void syIntAdrChk_dumpline(const char *label, Sint32 first, Sint32 count);
/* start a serial interface, and return CHECK_SCIF or CHECK_SCI for the one it
 * picked. the calls below use that one, and syIntAdrChk_finish stops it */
Sint32 syIntAdrChk_init(void);
void syIntAdrChk_putchar(char byte);
/* wait for a byte on SCIF and return it. on SCI, return '\r' when SCI's SCK
 * pin reads high */
/* @bug otherwise the original returns an unset byte, and the GCC port 0 */
Sint8 syIntAdrChk_getchar(void);
void syIntAdrChk_finish(void);
void syIntAdrChk_prints(const char *text);
/* print value as eight hex digits */
void syIntAdrChk_printh(Uint32 value);

#endif
