/* value's fraction, and its whole part in *iptr, without setting errno */

#include "runtime/whole_float.h"

extern const float _IFZEROS;

#include "runtime/classify_float.h"

float _in_modfs(float value, float *iptr)
{
    float fraction;
    int kind;

    *iptr = whole(value);
    if (*iptr == value) {
        fraction = _IFZEROS;
        kind = classify(value);
        if (kind & CLASS_NEGATIVE) {
            fraction = -fraction;
        }
    } else {
        fraction = value - *iptr;
    }
    return fraction;
}
