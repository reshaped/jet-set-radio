/* sine by a series in x through x^13. _in_coss passes it an |x| of about
 * pi/4 or less */

/* the coefficients of x^13, x^11 and so on down to x */
static const float coefficients[7] = {
    1.6058363146e-10F,
    -2.5052104613e-08F,
    2.755732055e-06F,
    -0.00019841271205F,
    0.0083333338844F,
    -0.16666668281F,
    1.0F,
};

#pragma inline(series)

static float series(float square)
{
    const float *coefficient = coefficients;
    float sum = *coefficient++;
    int i = 6;

    do {
        sum = (sum * square) + *coefficient++;
    } while (--i > 0);
    return sum;
}

float _app_sins(float x)
{
    return x * series(x * x);
}
