/* the startup, _INIT, which strt1.src jumps to. CODEWARRIOR_START selects
 * syStartCw 1.17, which strt2cw.c builds. without it the header is syStart
 * 1.13, which nothing builds */
#include <sg_ov.h>
#include <sg_xpt.h>

/* the stack's lowest byte and the byte past its top, and the word _INIT
 * fills it with: "SEGA" in memory order */
#define STACK_BOTTOM 0x8c00c000
#define STACK_TOP 0x8c00f400
#define STACK_FILL 0x41474553

#ifdef CODEWARRIOR_START
extern const char __0ShinobiVersion[];
#else
extern const char *__0ShinobiVersion;
#endif
/* the first word at each of these labels in strt1.src's tables. _DSGLH_BGN
 * is the program's module, which starts at _crt0. the rest are _INITSCT's
 * bounds */
extern OVMDL _DSGLH_BGN;
extern Uint8 *_B_BGN, *_B_END;
extern Uint8 *_D_BGN, *_D_END, *_D_ROM;
extern Uint8 *_BSG_BGN, *_BSG_END;
extern Uint8 *_DSG_BGN, *_DSG_END, *_DSG_ROM;
extern void main(void);

void _INITLIBH(void);
void _FINISHLIBH(void);
void _INITSCT(void);

#ifdef CODEWARRIOR_START
const char sygStartBuild[] =
    "\nsyStartCw Ver 1.17 Build:Dec 01 1999 12:18:00\n";
#else
char *sygStartBuild = "\nsyStart Ver 1.13 Build:Jun 01 1999 15:57:47\n";
#endif

void _INIT(void)
{
    Uint32 *stack_word;

    /* the only reference to __0ShinobiVersion. volatile keeps the compiler
     * from dropping it */
#ifdef CODEWARRIOR_START
    const char *volatile version = __0ShinobiVersion;
#else
    (void)*(volatile const char *)__0ShinobiVersion;
#endif
    for (stack_word = (Uint32 *)STACK_BOTTOM; stack_word < (Uint32 *)STACK_TOP;
         ++stack_word) {
        *stack_word = STACK_FILL;
    }
    _INITSCT();
    _INITLIBH();
    main();
    _FINISHLIBH();
}

void _INITLIBH(void)
{
    ovMdlEntryTbl(_DSGLH_BGN);
}

void _FINISHLIBH(void)
{
    ovMdlDeleteTbl(_DSGLH_BGN);
}

/* zero the bss and copy the initial data of the program, and then of the
 * SDK. the copies move no byte: every program's link puts _ram_end at
 * _ram_start, and _sdk_ram_end at _sdk_ram_start */
void _INITSCT(void)
{
    Uint8 *destination;
    Uint8 *initial;

    for (destination = _B_BGN; destination < _B_END; destination += 4) {
        *(Uint32 *)destination = 0;
    }
    for (destination = _D_BGN, initial = _D_ROM; destination < _D_END;
         ++destination, ++initial) {
        *destination = *initial;
    }
    for (destination = _BSG_BGN; destination < _BSG_END; ++destination) {
        *destination = 0;
    }
    for (destination = _DSG_BGN, initial = _DSG_ROM; destination < _DSG_END;
         ++destination, ++initial) {
        *destination = *initial;
    }
}
