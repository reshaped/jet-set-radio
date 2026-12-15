#include <ninja.h>
#include <mathf.h>

Int njCombination(Int n, Int k);

/* set odata's three Floats to the point at fr on a Bezier curve. idata holds
 * the curve's attr->iparam[0] control points, three Floats each */
void njBezierSpline(Float *idata, Float *odata, NJS_SPLINE *attr, Float fr)
{
    Int i, degree;
    Float frame = fr;
    Float weight;
    Float complement;

    degree = attr->iparam[0] - 1;
    complement = 1.0F - frame;
    odata[0] = 0.0F;
    odata[1] = 0.0F;
    odata[2] = 0.0F;
    for (i = 0; i <= degree; i++) {
        Int comb = njCombination(degree, i);
        Float a = powf(frame, i);
        Float b = powf(complement, degree - i);
        weight = comb * a * b;
        odata[0] += weight * idata[i * 3];
        odata[1] += weight * idata[i * 3 + 1];
        odata[2] += weight * idata[i * 3 + 2];
    }
}
