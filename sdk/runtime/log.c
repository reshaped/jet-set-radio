#include "runtime/math_result.h"

extern float _in_logs(float x);

float log(float x)
{
    float result = _in_logs(x);
    SET_MATH_ERRNO(result);
    return result;
}
