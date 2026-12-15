#include <string.h>
#ifdef NONMATCHING
#include "../gcc/memory.h"
typedef uint16_t copy16_t __attribute__((__may_alias__));
typedef uint32_t copy32_t __attribute__((__may_alias__));
#else
typedef short copy16_t;
typedef long copy32_t;
#endif

/* copy n bytes from s2 to s1 as memmove does, so the blocks may overlap. it
 * copies forward when s1 is below s2, and backward when s1 is above. it
 * moves longs where s1, s2 and n are all multiples of 4. it moves words where
 * all three are even, and bytes otherwise.
 *
 * the port names it memmove, and defines its own memcpy below */
#ifdef NONMATCHING
void *memmove(void *s1, const void *s2, size_t n)
#else
void *memcpy(void *s1, const void *s2, size_t n)
#endif
{
    unsigned long low;
    size_t words;
    size_t longs;

    if (s1 != s2 && n > 0) {
        low = (unsigned long)s1 | (unsigned long)s2 | n;
        longs = n >> 2;
        words = n >> 1;
#ifdef NONMATCHING
        /* C orders only pointers into one object, so the port compares the
         * addresses as integers */
        if ((uintptr_t)s1 < (uintptr_t)s2) {
#else
        if (s1 < s2) {
#endif
            if ((low & 1) == 0) {
                if ((low & 3) == 0) {
                    copy32_t *to = s1;
                    const copy32_t *from = s2;

                    n = longs;
                    do {
                        *to++ = *from++;
                    } while (--n != 0);
                } else {
                    copy16_t *to = s1;
                    const copy16_t *from = s2;

                    n = words;
                    do {
                        *to++ = *from++;
                    } while (--n != 0);
                }
            } else {
                char *to = s1;
                const char *from = s2;

                do {
                    *to++ = *from++;
                } while (--n != 0);
            }
        } else {
            if ((low & 1) == 0) {
                if ((low & 3) == 0) {
                    copy32_t *to = (copy32_t *)((char *)s1 + n);
                    const copy32_t *from =
                        (const copy32_t *)((const char *)s2 + n);

                    n = longs;
                    do {
                        *--to = *--from;
                    } while (--n != 0);
                } else {
                    copy16_t *to = (copy16_t *)((char *)s1 + n);
                    const copy16_t *from =
                        (const copy16_t *)((const char *)s2 + n);

                    n = words;
                    do {
                        *--to = *--from;
                    } while (--n != 0);
                }
            } else {
                char *to = (char *)s1 + n;
                const char *from = (const char *)s2 + n;

                do {
                    *--to = *--from;
                } while (--n != 0);
            }
        }
    }
    return s1;
}

#ifdef NONMATCHING
/* shz_memcpy calls memcpy for a copy shorter than this */
#define COPY_BY_SH4ZAM_FROM 32

/* SH4ZAM's copy, out of line, so that a short copy needs no stack frame */
static void *__attribute__((noinline)) copy_by_sh4zam(void *s1, const void *s2,
                                                      size_t n)
{
    return shz_memcpy(s1, s2, n);
}

/* shz_memcpy calls memcpy for a short copy or an unaligned source. memcpy
 * hands those to memmove, so that it never calls itself. memmove also takes
 * a copy that overlaps, or that lies outside cached system RAM */
void *memcpy(void *s1, const void *s2, size_t n)
{
    uintptr_t to = (uintptr_t)s1;
    uintptr_t from = (uintptr_t)s2;

    if (n < COPY_BY_SH4ZAM_FROM || (from & 3) != 0 ||
        !zam_in_system_ram(to, n) || !zam_in_system_ram(from, n) ||
        (to < from + n && from < to + n)) {
        return memmove(s1, s2, n);
    }
    return copy_by_sh4zam(s1, s2, n);
}
#endif
