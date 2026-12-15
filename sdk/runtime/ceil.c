#include "runtime/math_result.h"

extern float _in_ceils(float x);

float ceil(float x)
{
    float result = _in_ceils(x);
    SET_MATH_ERRNO(result);
    return result;
}
