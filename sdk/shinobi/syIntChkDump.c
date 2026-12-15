/* the address checker's report: the registers syIntBrkRteRte and the master
 * saved, then the hardware registers of sygIntAdrChk_adress */
#include <syIntChk.h>
#ifdef DREAMCAST
#include "../../engine/dc/crash.h"
#endif

/* the codes of the interrupts at levels 7, 5, 3 and 1. the report takes them
 * for the address checker's traps */
#define EVENT_IML7 0x300
#define EVENT_IML5 0x340
#define EVENT_IML3 0x380
#define EVENT_IML1 0x3c0

#define EXPEVT (*(volatile Uint32 *)0xff000024)
#define SB(offset) (0xa05f0000UL + (offset))

const Uint32 sygIntAdrChk_adress[] = {
    /* the SH-4's MMUCR, CCR, QACR0 and QACR1 */
    0xff000010, 0xff00001c, 0xff000038, 0xff00003c,
    /* the SH-4's DMA controller registers */
    0xffa00000, 0xffa00004, 0xffa00010, 0xffa00014, 0xffa0001c, 0xffa00020,
    0xffa00028, 0xffa0002c, 0xffa00030, 0xffa00034, 0xffa0003c, 0xffa00040,
    /* the system bus and graphics registers, through P2 */
    SB(0x6800), SB(0x6804), SB(0x6810), SB(0x6814), SB(0x6c04), SB(0x6c10),
    SB(0x7404), SB(0x7408), SB(0x740c), SB(0x7800), SB(0x7804), SB(0x7808),
    SB(0x780c), SB(0x7810), SB(0x7820), SB(0x7824), SB(0x7828), SB(0x782c),
    SB(0x7830), SB(0x7840), SB(0x7844), SB(0x7848), SB(0x784c), SB(0x7850),
    SB(0x7860), SB(0x7864), SB(0x7868), SB(0x786c), SB(0x7870), SB(0x7c00),
    SB(0x7c04), SB(0x7c08), SB(0x7c0c), SB(0x7c10), SB(0x8020), SB(0x802c),
    SB(0x8044), SB(0x8048), SB(0x8050), SB(0x8054), SB(0x8058), SB(0x805c),
    SB(0x8060), SB(0x8064), SB(0x8124), SB(0x8128), SB(0x812c), SB(0x8130),
    SB(0x8134), SB(0x8138), SB(0x8148), SB(0x814c), SB(0x8150)};

#define REGISTER_COUNT (sizeof(sygIntAdrChk_adress) / sizeof(Uint32))
/* the report prints the frame's registers ROW_WORDS to a row, and the
 * hardware registers LINE_REGISTERS to a line */
#define ROW_WORDS 8
#define LINE_REGISTERS 4

/* the words of syIntBrkRteRte's frame, by index. its own pushes are DBR, SGR
 * and R0_BANK to R7_BANK. the master's frame lies above them, from the float
 * banks up. the word between FRAME_FPUL and FRAME_R0 holds the master's SR.
 * FRAME_PC and FRAME_SR hold SPC and SSR, the interrupted PC and SR */
enum {
    FRAME_DBR = 0,
    FRAME_SGR = 1,
    FRAME_R0_BANK = 2,
    FRAME_FR0 = 10,
    FRAME_FR0_BANK = 26,
    FRAME_FPSCR = 42,
    FRAME_FPUL = 43,
    FRAME_R0 = 45,
    FRAME_MACL = 60,
    FRAME_MACH,
    FRAME_VBR,
    FRAME_GBR,
    FRAME_PR,
    FRAME_PC,
    FRAME_SR
};

/* the frame syIntChkDump is printing, for syIntAdrChk_dumpline */
static Uint32 *saved;

void syIntChkDump(Uint16 code, Uint32 *frame)
{
#ifdef DREAMCAST
    crash_interrupt(code, frame);
#else
    Sint32 port;
    Uint32 macl;
    Sint32 i;

    switch (code) {
    case EVENT_IML7:
    case EVENT_IML5:
    case EVENT_IML3:
    case EVENT_IML1:
        break;
    default:
        return;
    }
    saved = frame;
    port = syIntAdrChk_init();
    syIntAdrChk_prints("\r\n --- ADDRESS CHECKER TRAP --- \r\n");
    syIntAdrChk_dumpline("FR0-7:    ", FRAME_FR0, ROW_WORDS);
    syIntAdrChk_dumpline("FR8-15:   ", FRAME_FR0 + ROW_WORDS, ROW_WORDS);
    syIntAdrChk_dumpline("FR0-7(B): ", FRAME_FR0_BANK, ROW_WORDS);
    syIntAdrChk_dumpline("FR8-15(B):", FRAME_FR0_BANK + ROW_WORDS, ROW_WORDS);
    /* @bug the report labels FPSCR's word FPUL, and FPUL's word FPSCR */
    syIntAdrChk_prints("FPUL: ");
    syIntAdrChk_printh(saved[FRAME_FPSCR]);
    syIntAdrChk_prints(" FPSCR: ");
    syIntAdrChk_printh(saved[FRAME_FPUL]);
    syIntAdrChk_dumpline("\r\nR0-7:     ", FRAME_R0, ROW_WORDS);
    /* the frame has no word for R15. SGR holds R15 as the interrupt found
     * it. R8-15's row borrows MACL's word, the one after R14's, for SGR */
    macl = saved[FRAME_MACL];
    saved[FRAME_MACL] = saved[FRAME_SGR];
    syIntAdrChk_dumpline("R8-15:    ", FRAME_R0 + ROW_WORDS, ROW_WORDS);
    saved[FRAME_MACL] = macl;
    syIntAdrChk_dumpline("\r\nR0-7(B):  ", FRAME_R0_BANK, ROW_WORDS);
    syIntAdrChk_prints("MACL: ");
    syIntAdrChk_printh(saved[FRAME_MACL]);
    syIntAdrChk_prints(" MACH: ");
    syIntAdrChk_printh(saved[FRAME_MACH]);
    syIntAdrChk_prints("\r\nVBR: ");
    syIntAdrChk_printh(saved[FRAME_VBR]);
    syIntAdrChk_prints(" GBR: ");
    syIntAdrChk_printh(saved[FRAME_GBR]);
    syIntAdrChk_prints(" DBR: ");
    syIntAdrChk_printh(saved[FRAME_DBR]);
    syIntAdrChk_prints("\r\nPR: ");
    syIntAdrChk_printh(saved[FRAME_PR]);
    syIntAdrChk_prints(" PC: ");
    syIntAdrChk_printh(saved[FRAME_PC]);
    syIntAdrChk_prints(" SR: ");
    syIntAdrChk_printh(saved[FRAME_SR]);

    for (i = 0; i < (Sint32)REGISTER_COUNT; i++) {
        if (i % LINE_REGISTERS == 0) {
            syIntAdrChk_prints("\r\n");
        }
        syIntAdrChk_printh(sygIntAdrChk_adress[i]);
        syIntAdrChk_prints(":");
        syIntAdrChk_printh(*(volatile Uint32 *)sygIntAdrChk_adress[i]);
        syIntAdrChk_prints(" ");
    }
    syIntAdrChk_prints("\r\n");
    switch (port) {
    case CHECK_SCIF:
        syIntAdrChk_prints("Please, cancel the interrupt from ADRESS CHECKER,"
                           "\r\n then hit RETURN key.");
        break;
    case CHECK_SCI:
    default:
        syIntAdrChk_prints("Please, cancel the interrupt from ADRESS CHECKER.");
        break;
    }
    while (syIntAdrChk_getchar() != '\r') {
    }
    EXPEVT = code;
    syIntAdrChk_finish();
#endif
}

void syIntAdrChk_dumpline(const char *label, Sint32 first, Sint32 count)
{
    Sint32 i;

    syIntAdrChk_prints(label);
    for (i = first; i < first + count; i++) {
        syIntAdrChk_printh(saved[i]);
        syIntAdrChk_prints(" ");
    }
    syIntAdrChk_prints("\r\n");
}
