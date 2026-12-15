/* arc tangent by a series in x through x^11. _in_atans passes it an |x| of
 * an eighth or less */

/* the coefficients of x^11, x^9 and so on down to x */
static const float coefficients[6] = {
    -0.090907880105F, 0.11111111008F,  -0.14285715111F,
    0.20000000484F,   -0.33333334699F, 1.0F,
};

#pragma inline(series)

static float series(float square)
{
    const float *coefficient = coefficients;
    float sum = *coefficient++;
    int i = 5;

    do {
        sum = (sum * square) + *coefficient++;
    } while (--i > 0);
    return sum;
}

float _app_atans(float x)
{
    return x * series(x * x);
}
