#include <stdlib.h>

extern unsigned long _rnext;

/* ISO C's example generator, with its multiplier 1103515245 and its
 * increment 12345 */
int rand(void)
{
    _rnext = (_rnext * 1103515245) + 12345;
    return (_rnext >> 16) & RAND_MAX;
}
