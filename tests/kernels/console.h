/* the Dreamcast's FIPR, FTRV, FSCA and FSRRA as sh4_fpu_approx.h models them,
 * for the SH-4 machine in tests/sh4.py. each rounds toward zero and flushes
 * denormals to zero, as under FPSCR.RM = 1 and DN = 1. they model no FPSCR
 * cause or flag bit, and no trap. floats pass as their IEEE-754 bits, since a
 * host float conversion would quieten 0x7FBFFFFF. that is the SH-4's quiet
 * NaN, which the host reads as signalling */
#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

/* FIPR's approximation of the inner product of the four-float vectors fvm
 * and fvn */
uint32_t console_fipr(const uint32_t fvm[4], const uint32_t fvn[4]);

/* replace vector with FTRV's approximation of XMTRX times vector. xmtrx holds
 * XF0 to XF15 in order. vector[i] becomes the sum over j of
 * xmtrx[4 * j + i] * vector[j] */
void console_ftrv(const uint32_t xmtrx[16], uint32_t vector[4]);

/* write FSCA's approximations of angle's sine to pair[0] and of its cosine to
 * pair[1]. angle is in 1/65536 turns, and its high 16 bits are ignored */
void console_fsca(uint32_t angle, uint32_t pair[2]);

/* FSRRA's approximation of 1 / sqrt(x) */
uint32_t console_fsrra(uint32_t x);

#endif
