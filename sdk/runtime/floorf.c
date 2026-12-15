#include <errno.h>
#include <mathf.h>
#include "runtime/math_result.h"

extern float _in_floors(float x);

float floorf(float x)
{
    float result;

    result = _in_floors(x);
    SET_MATH_ERRNO(result);
    return result;
}
