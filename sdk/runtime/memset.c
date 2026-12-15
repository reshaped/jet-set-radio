#include <string.h>
#ifdef NONMATCHING
#include "../gcc/memory.h"

/* the shortest fill memset hands set_pairs, if it lies in cached system RAM.
 * a shorter fill stays in memset's byte loop */
#define SET_PAIRS_FROM 12
/* shz_memset8 needs its start aligned to PAIR_BYTES, and its length a
 * multiple of it */
#define PAIR_BYTES 8

typedef uint16_t fill16_t __attribute__((__may_alias__));
typedef uint32_t fill32_t __attribute__((__may_alias__));

/* shz_memset8's 64-bit value, as two equal longs. GCC builds the union with
 * one MOV, but (uint64_t)word << 32 | word with a DMULU */
union pair {
    uint64_t value;
    uint32_t longs[2];
};

/* fill the unaligned head and tail first, so that only s lives across the
 * aligned fill. set_pairs is out of line to keep a stack frame off memset's
 * short path */
static __attribute__((noinline)) void *set_pairs(void *s, int c, size_t n)
{
    _Static_assert(SET_PAIRS_FROM >= PAIR_BYTES - 1,
                   "set_pairs needs n of PAIR_BYTES - 1 or more");
    unsigned char *to = s;
    unsigned char *end = to + n;
    unsigned char byte = (unsigned char)c;
    uint32_t word = byte * 0x01010101U;
    union pair pair = {.longs = {word, word}};
    size_t head = -(uintptr_t)to % PAIR_BYTES;
    size_t tail = (uintptr_t)end % PAIR_BYTES;

    if (head & 1) {
        *to++ = byte;
    }
    if (head & 2) {
        *(fill16_t *)to = (uint16_t)word;
        to += 2;
    }
    if (head & 4) {
        *(fill32_t *)to = word;
        to += 4;
    }
    if (tail & 1) {
        *--end = byte;
    }
    if (tail & 2) {
        end -= 2;
        *(fill16_t *)end = (uint16_t)word;
    }
    if (tail & 4) {
        end -= 4;
        *(fill32_t *)end = word;
    }
    if (end > to) {
        shz_memset8(to, pair.value, end - to);
    }
    return s;
}
#endif

void *memset(void *s, int c, size_t n)
{
    size_t i;
    unsigned char *to = s;

#ifdef NONMATCHING
    if (n >= SET_PAIRS_FROM && zam_in_system_ram((uintptr_t)s, n)) {
        return set_pairs(s, c, n);
    }
#endif
    for (i = 0; i < n; ++i) {
        *to++ = (unsigned char)c;
    }
    return s;
}
