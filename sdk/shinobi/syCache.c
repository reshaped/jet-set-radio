/* the SH-4's cache control: CCR, the operand cache's lines over a range or
 * whole, and its RAM pages. writing a line back stores it to memory if the
 * cache changed it, and keeps it cached. invalidating a line discards it
 * unwritten. purging a line writes it back, then invalidates it */
#include <machine.h>
#include <sg_xpt.h>
#include <shinobi.h>

#ifndef NONMATCHING
/* the cache control register */
#define CCR (*(Uint32 *)0xff00001c)
#endif
/* writing 1 to CCR_OCI invalidates every line of the operand cache. writing
 * 1 to CCR_ICI invalidates every line of the instruction cache */
#define CCR_OCI 0x008
#define CCR_ICI 0x800
/* the ORA and OIX bits of ccr, a value of CCR, as 0 or 1. ORA selects RAM
 * mode, in which the operand cache keeps some of its entries as RAM. OIX
 * selects index mode, in which address bit 25 picks an entry's half in place
 * of bit 13 */
#define CCR_ORA_SHIFT 5
#define CCR_OIX_SHIFT 7
#define CCR_ORA(ccr) (((ccr) >> CCR_ORA_SHIFT) & 1)
#define CCR_OIX(ccr) (((ccr) >> CCR_OIX_SHIFT) & 1)
#define LINE_SHIFT 5
#define LINE_SIZE (1 << LINE_SHIFT)
#ifndef NONMATCHING
/* entry i's word in the operand cache's address array, which holds the
 * entry's tag and state. the tag is bits 10 to 28 of the line's physical
 * address. storing 0 purges the entry */
#define OC_ADDRESS_ARRAY 0xf4000000
#define OC_ENTRY(i) (*(Uint32 *)(OC_ADDRESS_ARRAY | ((i) << LINE_SHIFT)))
#endif
/* the address array's OC_ENTRIES entries form two halves of OC_HALF. in RAM
 * mode, only the first OC_CACHED entries of each half cache lines */
#define OC_ENTRIES 512
#define OC_HALF (OC_ENTRIES / 2)
#define OC_CACHED 128
/* an address under LINE_MASK is its line's address with bits 29 and 30
 * clear. that turns a P2 address into its P1 twin. under PHYSICAL_LINE_MASK
 * it is the line's 29-bit physical address, the form the entry walks compare */
#define LINE_MASK 0x9fffffe0
#define PHYSICAL_LINE_MASK 0x1fffffe0
/* the operand cache's RAM, as the CPU addresses it, in RAM_PAGES pages of
 * 1 << PAGE_SHIFT bytes */
#define CACHE_RAM 0x7c000000
#define RAM_PAGES 8
#define PAGE_SHIFT 10
#define CACHE_RAM_SIZE (RAM_PAGES << PAGE_SHIFT)
/* from a size of OCBI_WALK_MIN, syCacheOCBI walks the cache's entries in
 * place of the range's lines. syCacheOCBP and syCacheOCWB do so from
 * WRITE_BACK_WALK_MIN */
#define OCBI_WALK_MIN 0x30000
#define WRITE_BACK_WALK_MIN 0x10000

/* the entry walks must run in P2, the uncached mirror of memory. a caller
 * runs one through UNCACHED(walk). the port's UNCACHED calls the walk at its
 * P2 address. the original's is the walk itself. SHC inlines it into a caller
 * that enter_p2 has moved to P2 */
#ifdef NONMATCHING
#include "../gcc/cache.h"
#else
#define UNCACHED(walk) walk
#endif

/* the library exports this build stamp and version, which no header declares
 * and no code reads */
/* NOLINTBEGIN(misc-use-internal-linkage) */
#ifdef SYCACHE_201
const Uint8 sygCacheVer[4] = {2, 0, 1, 0};
const char sygCacheBuild[] = "\nsyCache Ver 2.01 Build:Mar 01 2000 22:08:51\n";
#else
const char *const sygCacheBuild =
    "\nsyCache Ver 1.52 Build:Jul 22 1999 18:55:18\n";
const Uint8 sygCacheVer[4] = {1, 5, 2, 0};
#endif
/* NOLINTEND(misc-use-internal-linkage) */

/* syCacheAllocCacheRAM has handed out pages 0 to cache_ram_pages - 1 */
static Uint32 cache_ram_pages;
/* each page's byte offset in the RAM. syCacheAllocCacheRAM stores it for each
 * page a request covers, even a request it refuses */
static Uint16 cache_ram_page_offset[RAM_PAGES];

/* clang-format off */
/* prefetch the size bytes from address, which starts a line. the loop
 * decrements its count before testing it, so a size of 0 prefetches 2^32
 * lines */
#pragma inline_asm(pref_lines)
static void pref_lines(void *address, Uint32 size)
{
        ADD         #31,R5
        SHLR2       R5
        SHLR2       R5
        SHLR        R5
?line:
        PREF        @R4
        DT          R5
        BF/S        ?line
        ADD         #32,R4
}

#ifndef NONMATCHING
/* jump to the P2 address of the code after this. the rest of the caller it
 * is inlined into then runs uncached */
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

/* invalidate the lines of the size bytes from address, as pref_lines
 * prefetches them */
#pragma inline_asm(ocbi_lines)
static void ocbi_lines(Uint32 address, Uint32 size)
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

/* invalidate the lines from first to last that entries 0 to 255 hold. with
 * ram set, the walk stops after entry 127. first is an address under
 * LINE_MASK, and last one under PHYSICAL_LINE_MASK. an entry's line address
 * is its tag's physical address ORed with the entry's offset in the array.
 * the walk compares that address with first less its bit 31, and with last.
 * OCBI takes the address with first's bit 31 ORed in */
#pragma inline_asm(ocbi_low_entries)
static void ocbi_low_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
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

/* ocbi_low_entries over entries 256 to 511 in index mode. with ram set, the
 * walk stops after entry 383. it ORs the entry's whole offset and R12 into
 * each line address. in index mode the offset's bit 13 marks the half, not
 * the line's bit 13. R12 holds whatever the caller left in it. the offset's
 * bit 13 and R12 can each make the address name another line */
#ifndef SYCACHE_201
#pragma inline_asm(ocbi_high_entries_ix)
static void ocbi_high_entries_ix(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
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
#endif

/* ocbi_low_entries over entries 256 to 511 outside index mode. with ram set,
 * the walk stops after entry 383 */
#pragma inline_asm(ocbi_high_entries)
static void ocbi_high_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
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

/* the ocbp_ walks match the ocbi_ walks above, but purge each line by
 * OCBP */
#pragma inline_asm(ocbp_lines)
static void ocbp_lines(Uint32 address, Uint32 size)
{
        ADD         #31,R5
        SHLR2       R5
        SHLR2       R5
        SHLR        R5
?line:
        OCBP        @R4
        DT          R5
        BF/S        ?line
        ADD         #32,R4
}

#pragma inline_asm(ocbp_low_entries)
static void ocbp_low_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBP        @R1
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

#ifndef SYCACHE_201
#pragma inline_asm(ocbp_high_entries_ix)
static void ocbp_high_entries_ix(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBP        @R1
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
#endif

#pragma inline_asm(ocbp_high_entries)
static void ocbp_high_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBP        @R1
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

/* the ocbwb_ walks match the ocbi_ walks above, but write each line back
 * by OCBWB */
#pragma inline_asm(ocbwb_lines)
static void ocbwb_lines(Uint32 address, Uint32 size)
{
        ADD         #31,R5
        SHLR2       R5
        SHLR2       R5
        SHLR        R5
?line:
        OCBWB       @R4
        DT          R5
        BF/S        ?line
        ADD         #32,R4
}

#pragma inline_asm(ocbwb_low_entries)
static void ocbwb_low_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBWB       @R1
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

#ifndef SYCACHE_201
#pragma inline_asm(ocbwb_high_entries_ix)
static void ocbwb_high_entries_ix(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBWB       @R1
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
#endif

#pragma inline_asm(ocbwb_high_entries)
static void ocbwb_high_entries(Uint32 first, Uint32 last, Bool ram)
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
        MOV.L       #H'80000000,R7
        AND         R4,R7
        NOT         R7,R7
        AND         R7,R4
        NOT         R7,R7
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
        OR          R7,R1
        OCBWB       @R1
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

#ifndef NONMATCHING
/* syCachePurgeAll runs these in P2 after its last store to the address
 * array. at least eight instructions then pass before it returns to cached
 * code */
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

/* clang-format on */

void syCachePREF_s(void *address, Uint32 size)
{
#ifdef NONMATCHING
    /* the port returns on a size of 0, which the loop below takes as 2^32
     * lines */
    if (!size) {
        return;
    }
#endif
    size += LINE_SIZE - 1;
    size >>= LINE_SHIFT;
    do {
        prefetch(address);
        address = (char *)address + LINE_SIZE;
    } while (--size);
}

void syCacheInit_P2_(Uint32 form)
{
    Sint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    syCachePurgeAll();
    CCR = form;
    CCR = (CCR & ~CCR_ICI) | CCR_ICI;
    CCR = (CCR & ~CCR_OCI) | CCR_OCI;
#ifdef NONMATCHING
    eight_nops();
#endif
    set_imask(mask);
}

#ifdef SYCACHE_201
void syCacheFinish_P2_(void)
{
    Uint32 form = 0;
    Sint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    syCachePurgeAll();
    CCR = form;
#ifdef NONMATCHING
    eight_nops();
#endif
    set_imask(mask);
}

Uint32 syCacheGetForm_P2_(void)
{
    return CCR;
}

void syCacheSetForm_P2_(Uint32 form)
{
    Sint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    syCachePurgeAll();
    CCR = form;
    CCR = (CCR & ~CCR_ICI) | CCR_ICI;
    CCR = (CCR & ~CCR_OCI) | CCR_OCI;
#ifdef NONMATCHING
    eight_nops();
#endif
    set_imask(mask);
}
#endif

void syCacheICI_P2_(void)
{
    CCR |= CCR_ICI;
#ifdef NONMATCHING
    eight_nops();
#endif
}

void syCacheOCI_P2_(void)
{
    CCR |= CCR_OCI;
#ifdef NONMATCHING
    eight_nops();
#endif
}

void syCacheOCBI(void *address, Uint32 size)
{
    Uint32 first;
    Uint32 last;
    Bool ram;
    Bool ix;
    Uint16 mask;

    if (size == 0) {
        return;
    }
    first = (Uint32)address & LINE_MASK;
    if (size < OCBI_WALK_MIN) {
        ocbi_lines(first, ((Uint32)address & (LINE_SIZE - 1)) + size);
    } else {
        mask = get_imask();
        set_imask(IMASK_ALL);
        enter_p2();
        last = ((Uint32)address + size - 1) & PHYSICAL_LINE_MASK;
        ram = CCR_ORA(CCR);
        ix = CCR_OIX(CCR);
        UNCACHED(ocbi_low_entries)(first, last, ram);
        if (ix) {
            UNCACHED(ocbi_high_entries_ix)(first, last, ram);
        } else {
            UNCACHED(ocbi_high_entries)(first, last, ram);
        }
        set_imask(mask);
    }
}

void syCacheOCBP(void *address, Uint32 size)
{
    Uint32 first;
    Uint32 last;
    Bool ram;
    Bool ix;
    Uint16 mask;

    if (size == 0) {
        return;
    }
    first = (Uint32)address & LINE_MASK;
    if (size < WRITE_BACK_WALK_MIN) {
        ocbp_lines(first, ((Uint32)address & (LINE_SIZE - 1)) + size);
    } else {
        mask = get_imask();
        set_imask(IMASK_ALL);
        enter_p2();
        last = ((Uint32)address + size - 1) & PHYSICAL_LINE_MASK;
        ram = CCR_ORA(CCR);
        ix = CCR_OIX(CCR);
        UNCACHED(ocbp_low_entries)(first, last, ram);
        if (ix) {
            UNCACHED(ocbp_high_entries_ix)(first, last, ram);
        } else {
            UNCACHED(ocbp_high_entries)(first, last, ram);
        }
        set_imask(mask);
    }
}

void syCacheOCWB(void *address, Uint32 size)
{
    Uint32 first;
    Uint32 last;
    Bool ram;
    Bool ix;
    Uint16 mask;

    if (size == 0) {
        return;
    }
    first = (Uint32)address & LINE_MASK;
    if (size < WRITE_BACK_WALK_MIN) {
        ocbwb_lines(first, ((Uint32)address & (LINE_SIZE - 1)) + size);
    } else {
        mask = get_imask();
        set_imask(IMASK_ALL);
        enter_p2();
        last = ((Uint32)address + size - 1) & PHYSICAL_LINE_MASK;
        ram = CCR_ORA(CCR);
        ix = CCR_OIX(CCR);
        UNCACHED(ocbwb_low_entries)(first, last, ram);
        if (ix) {
            UNCACHED(ocbwb_high_entries_ix)(first, last, ram);
        } else {
            UNCACHED(ocbwb_high_entries)(first, last, ram);
        }
        set_imask(mask);
    }
}

void syCachePREF(void *address, Uint32 size)
{
#ifdef NONMATCHING
    /* the port returns on a size of 0. from the start of a line, pref_lines
     * takes that size as 2^32 lines */
    if (!size) {
        return;
    }
#endif
    pref_lines((void *)((Uint32)address & LINE_MASK),
               ((Uint32)address & (LINE_SIZE - 1)) + size);
}

/* clang-format off */
#pragma inline_asm(syCacheMOVCAL)
void syCacheMOVCAL(void *address, Uint32 data)
{
        MOV         R5,R0
        MOVCA.L     R0,@R4
        RTS
        NOP
}
/* clang-format on */

void syCachePurgeAll(void)
{
#ifndef NONMATCHING
    Uint32 i;
#endif
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    UNCACHED(purge_entries)();
#else
    enter_p2();
    if (CCR_ORA(CCR) == 1) {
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
    eight_nops();
#endif
    set_imask(mask);
}

void syCacheAllocCacheRAM(void **address, Sint32 pages)
{
    Uint32 page;

    for (page = cache_ram_pages;
         page < cache_ram_pages + pages && page < RAM_PAGES; page++) {
        cache_ram_page_offset[page] = page << PAGE_SHIFT;
    }
    /* @bug a request that ends with the last page also leaves page at
     * RAM_PAGES. it is refused, so the last page is never handed out */
    if (page == RAM_PAGES) {
        goto full;
    }
    *address = (void *)((cache_ram_pages << PAGE_SHIFT) | CACHE_RAM);
    cache_ram_pages += pages;
full:;
}

void syCacheFreeCacheRAM(void *address)
{
    Uint32 page;

    /* @bug the loop compares each page's byte offset with the address's page
     * number. a page the loop visits has an offset of at least
     * 1 << PAGE_SHIFT, or 0 if no request has stored one. only an address in
     * page 0 matches, and only at such a page */
    for (page = cache_ram_pages; page > 0; page--) {
        if (cache_ram_page_offset[page] ==
            (((Uint32)address & (CACHE_RAM_SIZE - 1)) >> PAGE_SHIFT)) {
            cache_ram_pages--;
        }
    }
}
