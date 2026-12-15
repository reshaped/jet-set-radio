/* cosine by a series in x through x^12. _in_coss passes it an |x| of about
 * pi/4 or less */

/* the coefficients of x^12, x^10 and so on down to 1 */
static const float coefficients[7] = {
    2.0875609574e-09F,
    -2.7557314652e-07F,
    2.480158787e-05F,
    -0.0013888890098F,
    0.041666670702F,
    -0.50000000745F,
    1.0F,
};

float _app_coss(float x)
{
    float square = x * x;
    const float *coefficient = coefficients;
    int i = 6;

    x = *coefficient++;
    do {
        x = (x * square) + *coefficient++;
    } while (--i > 0);
    return x;
}
