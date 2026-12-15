#include "runtime/math_result.h"

extern float _in_log10s(float x);

float log10(float x)
{
    float result = _in_log10s(x);
    SET_MATH_ERRNO(result);
    return result;
}
