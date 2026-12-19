/* SHC's intrinsic functions, as the port defines them. machine.h includes
 * this file under NONMATCHING */
#ifndef JGR_GCC_SH4_H
#define JGR_GCC_SH4_H

#include <sg_xpt.h>
#include <sh4zam/shz_scalar.h>
#include <sh4zam/shz_trig.h>
#include <sh4zam/shz_vector.h>
#include <sh4zam/shz_xmtrx.h>

#if SHZ_BACKEND != SHZ_SH4 || !defined(__SH4_SINGLE_ONLY__)
#error "the Dreamcast SDK requires SH4ZAM and -m4-single-only"
#endif

/* _builtin_set_imask and _builtin_get_imask are always inlined, as SHC's
 * intrinsics are. a function that runs in P2, as syCacheInit_P2_ does, then
 * changes the mask without leaving P2 */
#define SR_IMASK_SHIFT 4
#define SR_IMASK_BITS 0xf
__attribute__((always_inline)) static inline void _builtin_set_imask(int mask)
{
    int sr;

    __asm__ volatile("stc sr,%0" : "=r"(sr));
    sr = (sr & ~(SR_IMASK_BITS << SR_IMASK_SHIFT)) |
         ((mask & SR_IMASK_BITS) << SR_IMASK_SHIFT);
    __asm__ volatile("ldc %0,sr" : : "r"(sr) : "t", "memory");
}

__attribute__((always_inline)) static inline int _builtin_get_imask(void)
{
    int sr;

    __asm__ volatile("stc sr,%0" : "=r"(sr));
    return (sr >> SR_IMASK_SHIFT) & SR_IMASK_BITS;
}

__attribute__((always_inline)) static inline void *_builtin_get_vbr(void)
{
    void *vbr;

    __asm__ volatile("stc vbr,%0" : "=r"(vbr));
    return vbr;
}

/* SHC's _builtin_set_fpscr writes all of FPSCR. __builtin_sh_set_fpscr keeps
 * its FR, SZ and PR bits, so the FPU bank SH4ZAM uses stays selected */
#define _builtin_set_fpscr __builtin_sh_set_fpscr
#define _builtin_get_fpscr __builtin_sh_get_fpscr

#define _builtin_sqrtf __builtin_sqrtf
#define _builtin_fabsf __builtin_fabsf

/* put the sine and cosine of angle, in 1/65536 turns, into *sinv and *cosv.
 * only angle's low 16 bits count */
static inline void _builtin_fsca(long angle, float *sinv, float *cosv)
{
    shz_sincos_t pair = shz_sincosu16_sh4((uint16_t)angle);

    *sinv = pair.sin;
    *cosv = pair.cos;
}

#define _builtin_fsrra shz_inv_sqrtf_fsrra_sh4

/* load XMTRX from the 16 floats at mx, or for _builtin_st_ext, store it
 * there. either takes mx at a float's alignment of 4 bytes, where SHC's pair
 * moves need 8 */
static inline void _builtin_ld_ext(float (*mx)[4])
{
    shz_xmtrx_load_unaligned_4x4((float *)mx);
}

static inline void _builtin_st_ext(float (*mx)[4])
{
    shz_xmtrx_store_unaligned_4x4((float *)mx);
}

static inline void _builtin_ftrv(float *vec1, float *vec2)
{
    shz_vec4_t v = shz_xmtrx_transform_vec4(shz_vec4_deref(vec1));

    vec2[0] = v.x;
    vec2[1] = v.y;
    vec2[2] = v.z;
    vec2[3] = v.w;
}

static inline int _builtin_tas(char *addr)
{
    int was_zero;

    __asm__ volatile("tas.b @%1\n\tmovt %0"
                     : "=r"(was_zero)
                     : "r"(addr)
                     : "t", "memory");
    return was_zero;
}

/* a PREF at a store queue's address writes the queue to memory. the memory
 * clobber keeps the stores that fill the queue ahead of the PREF */
static inline void _builtin_prefetch(const void *p)
{
    __asm__ volatile("pref @%0" : : "r"(p) : "memory");
}

#define _builtin_trapa(vector)                                                 \
    __asm__ volatile("trapa %0" : : "i"(vector) : "memory")

/* _slow_strcpy can't be called from C. it copies the string at R1 to R0,
 * returns R0, and changes only R1 and T. _builtin_strcpy calls it from asm,
 * so its declaration gives only its address */
void _slow_strcpy(void);
int _slow_strcmp1(const char *s1, const char *s2);

static inline char *_builtin_strcpy(char *s1, const char *s2)
{
    char *to;

    __asm__ volatile("mov %2,r1\n\tjsr @%3\n\tmov %1,r0\n\tmov r0,%0"
                     : "=r"(to)
                     : "r"(s1), "r"(s2), "r"(_slow_strcpy)
                     : "r0", "r1", "pr", "t", "memory");
    return to;
}

#define _builtin_strcmp _slow_strcmp1

#endif
