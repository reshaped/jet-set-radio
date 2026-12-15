/* cosine, without setting errno */

extern float _in_fmods(float x, float y, int *quotient);
extern float _app_sins(float x);
extern float _app_coss(float x);
extern const float _IFNANS, _IFONES;
extern const float _QUOPAIS;
extern const float _NQUOPAIS;

#include "runtime/classify_float.h"

float _in_coss(float x)
{
    float result;
    int octant;
    int kind = classify(x);

    if (kind & (CLASS_NAN | CLASS_INFINITE)) {
        return _IFNANS;
    }
    if (kind & CLASS_NEGATIVE) {
        x = -x;
    }
    /* x = octant pi/4 + r, for r from 0 to pi/4 */
    x = _in_fmods(x, _QUOPAIS, &octant);
    /* @bug float rounding can leave r above pi/4. _in_coss then returns 1,
     * whatever the octant */
    if (x > _QUOPAIS) {
        return _IFONES;
    }
    octant &= 7;
    /* the switch takes the angle from the nearest multiple of pi/2. that is r
     * in an even octant, and r - pi/4 in an odd one */
    if (octant & 1) {
        x = _NQUOPAIS + x;
    }
    switch (octant) {
    case 0:
    case 7:
        result = _app_coss(x);
        break;
    case 1:
    case 2:
        x = _app_sins(x);
        result = -x;
        break;
    case 3:
    case 4:
        x = _app_coss(x);
        result = -x;
        break;
    case 5:
    case 6:
        result = _app_sins(x);
        break;
    }
    return result;
}
