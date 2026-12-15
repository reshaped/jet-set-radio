#include "task/pool.h"

/* CodeWarrior compiles clear_bytes's loops as written. it moves no
 * invariant out of them, reduces no induction variable's strength, and
 * unrolls neither */
#pragma opt_loop_invariants off
#pragma opt_strength_reduction off
#pragma opt_unroll_loops off
void clear_bytes(void *address, unsigned size)
{
#ifdef NONMATCHING
    if (size) {
        __builtin_memset(address, 0, size);
    }
#else
    unsigned char *p = address;
    unsigned i = 0;
    if (i < size) {
        unsigned limit = size - 2;
        if (size > 2) {
            do {
                p[0] = 0;
                p[1] = 0;
                p += 2;
                i += 2;
            } while (i < limit);
        }
        for (; i < size; ++i) {
            *p++ = 0;
        }
    }
#endif
}
