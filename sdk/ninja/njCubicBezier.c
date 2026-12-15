#include <ninja.h>
#include <sg_xpt.h>

/* idata isn't const, as ninja.h declares it, though the function only reads
 * it */
/* NOLINTNEXTLINE(readability-non-const-parameter) */
void njCubicBezierSpline(Float *idata, Float *odata, NJS_SPLINE *attr,
                         Float frame)
{
    Float t = frame;
    Float u = 1.0F - t;
    Float w0 = u * u * u;
    Float w1 = t * u * u * 3.0F;
    Float w2 = t * t * u * 3.0F;
    Float w3 = t * t * t;

    /* odata[0] adds the first point's term last, as the original does. a float
     * sum's order is part of its result */
    odata[0] =
        (w1 * idata[3]) + (w2 * idata[6]) + (w3 * idata[9]) + (w0 * idata[0]);
    odata[1] =
        (w0 * idata[1]) + (w1 * idata[4]) + (w2 * idata[7]) + (w3 * idata[10]);
    odata[2] =
        (w0 * idata[2]) + (w1 * idata[5]) + (w2 * idata[8]) + (w3 * idata[11]);
}
