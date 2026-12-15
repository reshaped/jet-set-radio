#ifndef JGR_SYSTEM_BYTE_H
#define JGR_SYSTEM_BYTE_H

/* LOAD_U8_INTO(value, p) sets value to the byte at p, zero-extended.
 * CodeWarrior's arm writes MOV.B, which sign-extends, and then EXTU.B. the
 * asm fixes both instructions' registers and order, which a plain load leaves
 * to the compiler. it takes value and p as registers, so both must be register
 * variables */
#ifdef __MWERKS__
/* clang-format off */
#define LOAD_U8_INTO(value, p) \
    do { \
        asm { MOV.B @p, value } \
        asm { EXTU.B value, value } \
    } while (0)
/* clang-format on */
#else
#define LOAD_U8_INTO(value, p) ((value) = *(const unsigned char *)(p))
#endif

static inline unsigned char load_u8(register const void *p)
{
    register int value;
    LOAD_U8_INTO(value, p);
    return value;
}

#endif
