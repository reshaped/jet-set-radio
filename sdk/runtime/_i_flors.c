/* floor, without setting errno */

#include <mathf.h>
#include "runtime/whole_float.h"

float _in_floors(float x)
{
    float rounded;

    rounded = whole(x);
    if (*(int *)&x & F32_SIGN_MASK) {
        if (x != rounded) {
            rounded = _NIFONES + rounded;
        }
    }
    return rounded;
}
