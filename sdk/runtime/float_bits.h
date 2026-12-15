#ifndef JGR_RUNTIME_FLOAT_BITS_H
#define JGR_RUNTIME_FLOAT_BITS_H

/* masks of a float's IEEE 754 binary32 fields, and the bits of 1.0F */
#define F32_SIGN_MASK 0x80000000
#define F32_ABS_MASK 0x7fffffff
#define F32_EXP_MASK 0x7f800000
#define F32_FRAC_MASK 0x007fffff
#define F32_EXP_CLEAR_MASK 0x807fffff
#define F32_ONE_BITS 0x3f800000
/* the bits of 2^23, whose fraction is 0. a float whose exponent field is at
 * least this one's is whole, an infinity or a NaN */
#define F32_INT_LIMIT_EXP 0x4b000000
#define F32_EXP_SHIFT 23
#define F32_EXP_BIAS 127
#define F32_EXP_MAX 255

#endif
