#include <errno.h>
#include <mathf.h>
#include "runtime/math_result.h"

extern float _in_modfs(float value, float *iptr);

float modff(float value, float *iptr)
{
    float fraction;
    float whole;

    fraction = _in_modfs(value, &whole);
    *iptr = whole;
    SET_MATH_ERRNO(fraction);
    return fraction;
}
