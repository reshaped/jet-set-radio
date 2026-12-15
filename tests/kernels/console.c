#include "console.h"

#include <stdint.h>

#include "sh4_fpu_approx.h"

#define ROUND_TO_ZERO 1

uint32_t console_fipr(const uint32_t fvm[4], const uint32_t fvn[4])
{
    return sh4_fipr(fvm, fvn, ROUND_TO_ZERO);
}

void console_ftrv(const uint32_t xmtrx[16], uint32_t vector[4])
{
    sh4_ftrv(xmtrx, vector, ROUND_TO_ZERO);
}

void console_fsca(uint32_t angle, uint32_t pair[2])
{
    sh4_fsca(angle, ROUND_TO_ZERO, &pair[0], &pair[1]);
}

uint32_t console_fsrra(uint32_t x)
{
    return sh4_fsrra(x, ROUND_TO_ZERO);
}
