/* the setup of the CPU's exception and interrupt entry. syIntInit copies
 * syIntIsr.src's stubs to VBR, and syIntEnableInt sets the interrupt mask */
#include <machine.h>
#include <sg_xpt.h>
#include <shinobi.h>

#ifndef NONMATCHING
/* the cache control register, and its bit that invalidates the instruction
 * cache */
#define CCR (*(Uint32 *)0xff00001cUL)
#define CCR_ICI 0x800
#endif

/* the exception and interrupt codes, every 0x20 from 0x40 to 0x800 */
#define FIRST_CODE 0x40
#define CODE_END 0x820
#define CODE_STEP 0x20
/* the vectors syIntInit fills, as offsets from VBR: general exceptions, TLB
 * misses and interrupts */
#define GENERAL_VECTOR 0x100
#define TLB_MISS_VECTOR 0x400
#define INTERRUPT_VECTOR 0x600

/* the stubs syIntInit copies, each from its top label through the word at
 * its bottom label. under DREAMCAST, crash_vector to crash_vector_last stands
 * in for the exception stub */
extern Uint32 syIntISRRTE;
extern Uint32 syIntISRRTE_Bottom;
#ifdef DREAMCAST
extern Uint32 crash_vector, crash_vector_last;
#else
extern Uint32 syIntExpISRTop;
extern Uint32 syIntExpISRBottom;
#endif
extern Uint32 syIntISRTop;
extern Uint32 syIntISRBottom;
/* the words the stubs jump through, and the two masters syIntInit puts there
 * by mode. syIntMasterISR runs a code's handler on the interrupted stack.
 * syIntMasterISR_2 runs the outermost level on syIntIntStack */
extern void (*syIntExpMastISR)(void);
extern void (*syIntMastISR)(void);
extern void syIntMasterISR(void);
extern void syIntMasterISR_2(void);
extern Sint32 syIntNestCount;
extern void *syIntIntStack;

const char *const sygIntBuild = "\nsyInt Ver 1.50 Build:May 31 1999 16:38:10\n";
const Uint8 sygIntVer[4] = {1, 5, 0, 0};

/* the inline_asm functions below, declared for the uses above them. clang
 * never sees their bodies, so it takes them for undefined */
/* NOLINTBEGIN(clang-diagnostic-undefined-internal) */
static void purge_lines(void *address, Sint32 bytes);
static void unblock_exceptions(void);
/* NOLINTEND(clang-diagnostic-undefined-internal) */

/* INSTALL_STUB copies the stub from top through bottom to VBR + offset, then
 * purges the copy's lines */
#ifdef NONMATCHING
static void install_stub(Uint32 *top, Uint32 *bottom, Uint32 offset)
{
    Uint32 base = (Uint32)get_vbr() + offset;
    Uint32 bytes = (Uint32)bottom - (Uint32)top + sizeof(Uint32);
    Uint32 i;

    for (i = 0; i < bytes; i += sizeof(Uint32)) {
        *(Uint32 *)(base + i) = *(Uint32 *)((Uint32)top + i);
    }
    purge_lines((void *)base, bytes);
}
#define INSTALL_STUB install_stub
#else
/* @bug the purge after the copy starts offset words past VBR, not offset
 * bytes, so only the stub at offset 0 has its copy purged */
#define INSTALL_STUB(top, bottom, offset)                                      \
    {                                                                          \
        Uint32 *to = (Uint32 *)((char *)get_vbr() + (offset));                 \
        Uint32 *from = (top);                                                  \
        while (from <= (bottom)) {                                             \
            *to++ = *from++;                                                   \
        }                                                                      \
        purge_lines((Uint32 *)get_vbr() + (offset),                            \
                    (char *)to - ((char *)get_vbr() + (offset)));              \
    }
#endif

/* clang-format off */
/* write back and invalidate bytes / 32 + 1 operand cache lines from
 * address */
#pragma inline_asm(purge_lines)
static void purge_lines(void *address, Sint32 bytes)
{
        SHLR2       R5
        SHLR2       R5
        SHLR        R5
        ADD         #1,R5
?LINE:
        OCBP        @R4
        DT          R5
        BF/S        ?LINE
        ADD         #32,R4
}

/* clear SR.BL */
#pragma inline_asm(unblock_exceptions)
static void unblock_exceptions(void)
{
        STC         SR,R0
        MOV.L       ?BLOCK,R1
        AND         R1,R0
        LDC         R0,SR
        BRA         ?DONE
        NOP
        .ALIGN      4
?BLOCK:
        .DATA.L     H'EFFFFFFF
?DONE:
}

#pragma inline_asm(syIntEnableInt)
void syIntEnableInt(Uint32 level)
{
        SHLL        R4
        SHLL        R4
        SHLL        R4
        SHLL        R4
        STC         SR,R0
        MOV.L       ?MASK,R1
        AND         R1,R0
        OR          R4,R0
        LDC         R0,SR
        RTS
        NOP
        .ALIGN      4
?MASK:
        .DATA.L     H'EFFFFF0F
}
/* clang-format on */

void syIntInit(Uint32 mode, void *stack)
{
    Sint32 level = get_imask();
    Sint32 code;

    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    /* the port invalidates through syCacheICI, which writes CCR from P2 */
    syCacheICI();
#else
    CCR |= CCR_ICI;
#endif
    if (mode == SYD_INT_MODE_INTSTACK) {
        syIntExpMastISR = syIntMasterISR_2;
        syIntMastISR = syIntMasterISR_2;
        syIntNestCount = 0;
        syIntIntStack = stack;
    } else {
        syIntExpMastISR = syIntMasterISR;
        syIntMastISR = syIntMasterISR;
        syIntNestCount = 0;
        syIntIntStack = NULL;
    }
    INSTALL_STUB(&syIntISRRTE, &syIntISRRTE_Bottom, 0);
#ifdef DREAMCAST
    INSTALL_STUB(&crash_vector, &crash_vector_last, GENERAL_VECTOR);
    INSTALL_STUB(&crash_vector, &crash_vector_last, TLB_MISS_VECTOR);
#else
    INSTALL_STUB(&syIntExpISRTop, &syIntExpISRBottom, GENERAL_VECTOR);
    INSTALL_STUB(&syIntExpISRTop, &syIntExpISRBottom, TLB_MISS_VECTOR);
#endif
    INSTALL_STUB(&syIntISRTop, &syIntISRBottom, INTERRUPT_VECTOR);
    set_imask(level);
    for (code = FIRST_CODE; code < CODE_END; code += CODE_STEP) {
        USER_VECT(code) = (Uint32)syIntBrkRteRte;
    }
    unblock_exceptions();
}
