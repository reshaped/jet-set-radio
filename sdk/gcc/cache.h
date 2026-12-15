/* the port's operand cache walks, for syCache.c and adx_fcch.c. each
 * includes this under NONMATCHING, after defining OC_ENTRIES, OC_HALF and
 * OC_CACHED */
#ifndef JGR_GCC_CACHE_H
#define JGR_GCC_CACHE_H

#define CCR (*(volatile Uint32 *)0xff00001c)
/* CCR's ORA bit, which selects RAM mode. in RAM mode, the operand cache
 * keeps some of its entries as RAM */
#define CCR_ORA_BIT (1U << 5)
/* OC_ENTRY(i) is entry i's word in the operand cache's address array, which
 * holds the entry's tag and state. a store of 0 writes the entry's line back
 * if it is dirty, then invalidates it */
#define OC_ADDRESS_ARRAY 0xf4000000
#define OC_ENTRY_SHIFT 5
#define OC_ENTRY(i)                                                            \
    (*(volatile Uint32 *)(OC_ADDRESS_ARRAY | ((i) << OC_ENTRY_SHIFT)))

/* in the original, enter_p2 moves the rest of its caller to P2, the uncached
 * mirror of memory. the walks SHC inlines after it run there. the port calls
 * each walk out of line, through UNCACHED(walk), the walk at its P2 address.
 * the port's enter_p2 does nothing */
#define UNCACHED(walk) ((__typeof__(&(walk)))((Uint32)(walk) | P2))
static inline __attribute__((always_inline)) void enter_p2(void)
{
}

/* the SH-4 needs eight instructions after a cache write before a branch to
 * cached code. a cache write is a store to CCR or to a cache's address array.
 * GCC can place a return right after the store, so the NOPs go between them */
static inline __attribute__((always_inline)) void eight_nops(void)
{
    __asm__ volatile(".rept 8\n\tnop\n\t.endr" : : : "memory");
}

/* write back and invalidate every line the operand cache holds. in RAM mode,
 * only the first OC_CACHED entries of each half hold lines. call it through
 * UNCACHED, so that its stores and the NOPs after them run in P2 */
static __attribute__((noipa)) void purge_entries(void)
{
    Uint32 i;

    if (CCR & CCR_ORA_BIT) {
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
}

#endif
