#ifdef NONMATCHING
#include <sh4zam/shz_trig.h>
#endif
#include "runtime/math_result.h"

extern float _in_acoss(float x);

float acos(float x)
{
#ifdef NONMATCHING
    /* shz_acosf clamps an x outside -1 to 1. the port leaves those to
     * _in_acoss, which returns a NaN for them. acos then sets errno to EDOM
     * for the NaN */
    if (shz_fabsf(x) <= 1.0F) {
        return shz_acosf(x);
    }
#endif
    float result = _in_acoss(x);
    SET_MATH_ERRNO(result);
    return result;
}
