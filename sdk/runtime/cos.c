#ifdef NONMATCHING
#include <sh4zam/shz_trig.h>

/* the port takes SH4ZAM's cosine for an |x| up to this, and _in_coss's
 * above it */
#define SH4ZAM_COS_MAX 65536.0F
#endif
#include "runtime/math_result.h"

extern float _in_coss(float x);

/* the port's cos takes and returns the double math.h declares.
 * -m4-single-only makes that 32 bits, as -fpu=single does for SHC */
#ifdef NONMATCHING
double cos(double x)
#else
float cos(float x)
#endif
{
#ifdef NONMATCHING
    if (shz_fabsf(x) <= SH4ZAM_COS_MAX) {
        return shz_cosf(x);
    }
#endif
    float result = _in_coss(x);
    SET_MATH_ERRNO(result);
    return result;
}
