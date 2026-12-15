#include <ninja.h>

Int njCombination(Int n, Int k)
{
    Int denominator = 1;
    Int numerator = 1;

    while (k) {
        denominator *= k;
        numerator *= n - k + 1;
        k--;
    }
    return numerator / denominator;
}
