#include "runtime/math_result.h"

extern float _in_pows(float x, float y);

float pow(float x, float y)
{
    float result = _in_pows(x, y);
    SET_MATH_ERRNO(result);
    return result;
}
