/* the ADX file system's calls on the SH-4's operand cache. a line dropped is
 * invalidated, and none of its bytes is written back. a line purged is
 * written back first if the cache changed it */
#include <adx_fcch.h>
#include <machine.h>
#include <sg_xpt.h>

#ifndef NONMATCHING
/* the cache control register */
#define CCR (*(Uint32 *)0xff00001c)
#endif
/* a 1 written to CCR_OCI drops every line of the operand cache. a 1 written
 * to CCR_ICI drops every line of the instruction cache */
#define CCR_OCI 0x008
#define CCR_ICI 0x800
/* CCR's ORA and OIX bits, as 0 or 1. ORA selects RAM mode, in which the
 * operand cache keeps some of its entries as RAM. OIX selects index mode, in
 * which address bit 25 picks an entry's half in place of bit 13 */
#define CCR_ORA ((CCR >> 5) & 1)
#define CCR_OIX ((CCR >> 7) & 1)
#ifndef NONMATCHING
/* the operand cache's address array, whose entries lie a line apart */
#define OC_ARRAY 0xf4000000
#define LINE_SHIFT 5
/* entry i's word in the address array: its tag and state. the tag holds bits
 * 10 to 28 of the line's address. a store of 0 purges the entry's line */
#define OC_ENTRY(i) (*(Uint32 *)(OC_ARRAY | ((i) << LINE_SHIFT)))
#endif
/* the array's OC_ENTRIES entries form two halves of OC_HALF. in RAM mode,
 * only the first OC_CACHED entries of each half cache lines */
#define OC_ENTRIES 512
#define OC_HALF (OC_ENTRIES / 2)
#define OC_CACHED 128
#define LINE_SIZE 32
/* LINE_MASK gives an address's line as a 29-bit physical address. the entry
 * walks compare lines in that form */
#define LINE_MASK 0x1fffffe0
/* ADXF_Ocbi drops a range of at least this many bytes by one pass over the
 * cache's entries, and a shorter one line by line */
#define OCBI_WALK_MIN 0x30000

/* UNCACHED(walk) gives a walk over the cache's entries that runs in P2. SHC
 * inlines each walk into a caller that enter_p2 has moved to P2 */
#ifdef NONMATCHING
#include "../gcc/cache.h"
#else
#define UNCACHED(walk) walk
#endif

const Uint8 adxf_cch_ver[4] = {1, 3, 5, 0};

/* clang-format off */
#ifndef __clang__
#ifndef NONMATCHING
/* go on at the next instruction's address in P2, so that the rest of the
 * caller runs uncached. P2 maps the same memory as P1, without the cache */
#pragma inline_asm(enter_p2)
static void enter_p2(void)
{
        MOVA        ?uncached,R0
        MOV.L       ?p2,R1
        OR          R0,R1
        JMP         @R1
        NOP
        .ALIGN      4
?p2:
        .DATA.L     H'A0000000
?uncached:
}
#endif

/* drop the lines that hold the nbyte bytes from first. first is a line's
 * address, and nbyte isn't 0 */
#pragma inline_asm(ocbi_lines)
static void ocbi_lines(Uint32 first, Uint32 nbyte)
{
        ADD         #31,R5
        SHLR2       R5
        SHLR2       R5
        SHLR        R5
?line:
        OCBI        @R4
        DT          R5
        BF/S        ?line
        ADD         #32,R4
}

/* drop each line from first to last that the first half's entries hold.
 * first and last are lines as LINE_MASK gives them. an entry's line is its tag
 * ORed with the entry's offset in the address array. with ram set, the walk
 * stops after the half's first OC_CACHED entries */
#pragma inline_asm(ocbi_low_entries)
static void ocbi_low_entries(Uint32 first, Uint32 last, Uint32 ram)
{
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        MOV.L       #H'00000000,R0
        MOV.L       #H'F4000000,R8
        MOV.L       #H'1FFFFC00,R9
        MOV.L       #H'00001FFF,R10
        MOV.L       #H'00002000,R2
        MOV.L       #H'00000FE0,R3
        BRA         ?test
        NOP
?entry:
        MOV         R0,R1
        OR          R8,R1
        MOV.L       @R1,R1
        AND         R9,R1
        OR          R0,R1
        CMP/HI      R1,R4
        BT          ?next
        CMP/HI      R5,R1
        BT          ?next
        OCBI        @R1
?next:
        TST         R6,R6
        BT          ?step
        CMP/EQ      R0,R3
        BT          ?done
?step:
        ADD         #32,R0
?test:
        CMP/HI      R0,R2
        BT          ?entry
?done:
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R10
}

/* ocbi_low_entries over the second half's entries, for CCR_OIX 0 */
#pragma inline_asm(ocbi_high_entries)
static void ocbi_high_entries(Uint32 first, Uint32 last, Uint32 ram)
{
        MOV.L       R11,@-R15
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        MOV.L       #H'00002000,R0
        MOV.L       #H'F4000000,R8
        MOV.L       #H'1FFFFC00,R9
        MOV.L       #H'00001FFF,R10
        MOV.L       #H'00004000,R2
        MOV.L       #H'00002FE0,R3
        BRA         ?test
        NOP
?entry:
        MOV         R0,R1
        OR          R8,R1
        MOV.L       @R1,R1
        AND         R9,R1
        OR          R0,R1
        CMP/HI      R1,R4
        BT          ?next
        CMP/HI      R5,R1
        BT          ?next
        OCBI        @R1
?next:
        TST         R6,R6
        BT          ?step
        CMP/EQ      R0,R3
        BT          ?done
?step:
        ADD         #32,R0
?test:
        CMP/HI      R0,R2
        BT          ?entry
?done:
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R10
        MOV.L       @R15+,R11
}

/* the walk ADXF_Ocbi takes in place of ocbi_high_entries in index mode */
/* @bug the walk ORs last into each line it compares, so last is the one
 * line it can drop. the original's walk ORs R12, which holds last at
 * ADXF_Ocbi's call */
#ifdef NONMATCHING
/* the tag's bits of an address-array word */
#define TAG_MASK 0x1ffffc00
static __attribute__((noipa)) void ocbi_high_entries_ix(Uint32 first,
                                                        Uint32 last,
                                                        Uint32 ram)
{
    Uint32 i;
    Uint32 line;

    for (i = OC_HALF; i < OC_ENTRIES; i++) {
        line = (OC_ENTRY(i) & TAG_MASK) | (i * LINE_SIZE) | last;
        if (line >= first && line <= last) {
            __asm__ volatile("ocbi @%0" : : "r"(line) : "memory");
        }
        if (ram && i == OC_HALF + OC_CACHED - 1) {
            break;
        }
    }
}
#else
#pragma inline_asm(ocbi_high_entries_ix)
static void ocbi_high_entries_ix(Uint32 first, Uint32 last, Uint32 ram)
{
        MOV.L       R11,@-R15
        MOV.L       R10,@-R15
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        MOV.L       #H'00002000,R0
        MOV.L       #H'F4000000,R8
        MOV.L       #H'1FFFFC00,R9
        MOV.L       #H'00001FFF,R10
        MOV.L       #H'00004000,R2
        MOV.L       #H'00002FE0,R3
        BRA         ?test
        NOP
?entry:
        MOV         R0,R1
        OR          R8,R1
        MOV.L       @R1,R1
        AND         R9,R1
        OR          R0,R1
        MOV         R0,R11
        AND         R10,R11
        OR          R11,R1
        OR          R12,R1
        CMP/HI      R1,R4
        BT          ?next
        CMP/HI      R5,R1
        BT          ?next
        OCBI        @R1
?next:
        TST         R6,R6
        BT          ?step
        CMP/EQ      R0,R3
        BT          ?done
?step:
        ADD         #32,R0
?test:
        CMP/HI      R0,R2
        BT          ?entry
?done:
        MOV.L       @R15+,R8
        MOV.L       @R15+,R9
        MOV.L       @R15+,R10
        MOV.L       @R15+,R11
}

/* a write to a cache's address array needs eight instructions after it before
 * a branch to cached code. these follow adxf_purge_all's last store, which it
 * makes in P2 */
#pragma inline_asm(eight_nops)
static void eight_nops(void)
{
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
        NOP
}
#endif
#else
/* clang can't parse an inline_asm body. it reads these declarations in place
 * of the functions above, and nothing defines them */
/* NOLINTBEGIN(clang-diagnostic-undefined-internal) */
static void enter_p2(void);
static void ocbi_lines(Uint32 first, Uint32 nbyte);
static void ocbi_low_entries(Uint32 first, Uint32 last, Uint32 ram);
static void ocbi_high_entries(Uint32 first, Uint32 last, Uint32 ram);
static void ocbi_high_entries_ix(Uint32 first, Uint32 last, Uint32 ram);
static void eight_nops(void);
/* NOLINTEND(clang-diagnostic-undefined-internal) */
#endif
/* clang-format on */

void adxf_purge_all(void)
{
#ifndef NONMATCHING
    Uint32 i;
#endif
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    UNCACHED(purge_entries)();
    set_imask(mask);
#else
    enter_p2();
    if (CCR_ORA == 1) {
        for (i = 0; i < OC_CACHED; i++) {
            OC_ENTRY(i) = 0;
        }
        for (i = OC_HALF; i < OC_HALF + OC_CACHED; i++) {
            OC_ENTRY(i) = 0;
        }
    } else {
        for (i = 0; i < OC_ENTRIES; i++) {
            OC_ENTRY(i) = 0;
        }
    }
    set_imask(mask);
    eight_nops();
#endif
}

void ADXF_InitCache_P2_(Uint32 ccr)
{
    adxf_purge_all();
    CCR = ccr;
    CCR = (CCR & ~CCR_ICI) | CCR_ICI;
    CCR = (CCR & ~CCR_OCI) | CCR_OCI;
#ifdef NONMATCHING
    eight_nops();
#endif
}

void ADXF_Ocbi(void *buf, Sint32 bsize)
{
    Uint32 first;
    Uint32 last;
    Uint32 ram;
    Uint32 ix;
    Uint16 mask;

    if (bsize == 0) {
        return;
    }
    first = (Uint32)buf & LINE_MASK;
    if ((Uint32)bsize < OCBI_WALK_MIN) {
        ocbi_lines(first, ((Uint32)buf & (LINE_SIZE - 1)) + bsize);
    } else {
        mask = get_imask();
        set_imask(IMASK_ALL);
        enter_p2();
        last = ((Uint32)buf + bsize - 1) & LINE_MASK;
        ram = CCR_ORA;
        ix = CCR_OIX;
        UNCACHED(ocbi_low_entries)(first, last, ram);
        if (ix) {
            UNCACHED(ocbi_high_entries_ix)(first, last, ram);
        } else {
            UNCACHED(ocbi_high_entries)(first, last, ram);
        }
        set_imask(mask);
    }
}
