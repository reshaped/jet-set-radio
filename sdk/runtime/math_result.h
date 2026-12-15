#ifndef JGR_MATH_RESULT_H
#define JGR_MATH_RESULT_H

#include <errno.h>
#include "runtime/float_bits.h"

/* set errno by result, a float variable: EDOM for a NaN, and ERANGE for an
 * infinity. any other value leaves errno as it is */
#define SET_MATH_ERRNO(result)                                                 \
    do {                                                                       \
        if ((*(unsigned long *)&result & F32_EXP_MASK) == F32_EXP_MASK) {      \
            if (*(unsigned long *)&result & F32_FRAC_MASK)                     \
                errno = EDOM;                                                  \
            else                                                               \
                errno = ERANGE;                                                \
        }                                                                      \
    } while (0)

#endif
