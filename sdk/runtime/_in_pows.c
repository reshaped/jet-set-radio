/* x^y, without setting errno. a zero x with a y of 0 or below gives a NaN.
 * ISO C gives 1 or an infinity */

#include <mathf.h>
#include "runtime/classify_float.h"
#include "runtime/whole_float.h"

float _in_pows(float x, float y)
{
    int x_kind = classify(x);
    int y_kind = classify(y);
    float half;

    if ((x_kind | y_kind) & CLASS_NAN) {
        return _IFNANS;
    } else if (x_kind & CLASS_ZERO) {
        if (y_kind & (CLASS_ZERO | CLASS_NEGATIVE)) {
            return _IFNANS;
        } else {
            return _IFZEROS;
        }
    }
    if (y_kind & CLASS_ZERO) {
        return _IFONES;
    }
    if (x_kind & CLASS_NEGATIVE) {
        /* a negative x needs a finite integral y, or the result is a NaN.
         * an odd y negates the result */
        if (y == whole(y) && !(y_kind & CLASS_INFINITE)) {
            x = -x;
            x = _in_exps(_in_logs(x) * y);
            half = _in_ldexps(y, -1);
            if (half != whole(half)) {
                x = -x;
            }
            return x;
        } else {
            return _IFNANS;
        }
    } else {
        return _in_exps(_in_logs(x) * y);
    }
}
