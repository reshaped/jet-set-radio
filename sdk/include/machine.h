/* SHC's intrinsic functions, as far as the sources use them, and the SH-4's
 * address areas */
#ifndef MACHINE_H
#define MACHINE_H

#ifdef NONMATCHING
#include "../gcc/sh4.h"
#endif

/* set_imask and get_imask write and read SR's interrupt mask. get_vbr
 * returns VBR, the base address of the exception and interrupt handlers */
#define set_imask(mask) _builtin_set_imask(mask)
#define get_imask() _builtin_get_imask()
#define get_vbr() _builtin_get_vbr()
/* the highest interrupt mask, which holds off every interrupt but NMI. a
 * mask of 0 holds off none */
#define IMASK_ALL 15

/* an address's top three bits select its area, and PHYSICAL clears them. an
 * address ORed with P2 reaches the same memory through the P2 area, uncached */
#define P2 0xa0000000
#define PHYSICAL 0x1fffffff

/* set_fpscr and get_fpscr write and read FPSCR, the FPU's status and control
 * register */
#define set_fpscr(cr) _builtin_set_fpscr(cr)
#define get_fpscr() _builtin_get_fpscr()

/* TAS.B: in one indivisible operation, set bit 7 of the byte at addr and
 * return whether the byte was 0 */
#define tas(addr) _builtin_tas(addr)

/* PREF: prefetch the cache line at p. at a store queue address, write that
 * store queue to memory */
#define prefetch(p) _builtin_prefetch(p)

/* store XMTRX, the matrix in XF0 to XF15, in the 16 floats at m, in that
 * order */
#define st_ext(m) _builtin_st_ext(m)

/* TRAPA #trap_no: trap unconditionally, with trap_no << 2 in TRA */
#define trapa(trap_no) _builtin_trapa(trap_no)

/* FPSCR's DN bit, which has the FPU take a denormal number as zero */
#define FPSCR_DN 0x40000
/* FSCA: store the sine and cosine of angle in *sinv and *cosv. a full turn
 * is 65536 */
#define fsca(angle, sinv, cosv) _builtin_fsca(angle, sinv, cosv)
/* FSRRA: an approximation of 1 over the square root of x */
#define fsrra(x) _builtin_fsrra(x)
/* load XMTRX from the 16 floats at mx, as st_ext stores them */
#define ld_ext(mx) _builtin_ld_ext(mx)

#endif
