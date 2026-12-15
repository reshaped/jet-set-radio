/* the helpers and names the C runtime's number conversions share. a number
 * is n bytes, most significant first. a fraction is such a number whose top
 * bit is set. its exponent is the power of 2 that bit stands for */
#ifndef MULTIPREC_H
#define MULTIPREC_H

/* a fraction's top bit, in its first byte */
#define LEADING_BIT 0x80

/* _mult64's and _div64's results carry a ninth byte for _rnd. its top two
 * bits are the two after the fraction's 64, and the sticky bit follows them.
 * the sticky bit is set when any bit after it is. STICKY_BIT numbers it from
 * 0 at the top, as _setsbit counts. STICKY_MASK is its mask in the ninth
 * byte, and ROUND_MASK the mask of all three */
#define STICKY_BIT 66
#define STICKY_MASK 0x20
#define ROUND_MASK 0xe0

/* a double's exponent bias, the exponent field of an infinity or a NaN, and
 * the bits of its fraction */
#define F64_EXP_BIAS 1023
#define F64_EXP_MAX 0x7ff
#define F64_FRAC_BITS 52

/* _duchek's results, for a finite double, a NaN and an infinity */
enum { DUCHEK_FINITE, DUCHEK_NAN, DUCHEK_INFINITY };
/* _xti's results */
enum {
    XTI_FINITE = 0,
    XTI_POSITIVE_INFINITY = 1,
    XTI_NEGATIVE_INFINITY = -1,
    XTI_NAN = 2
};

/* shift bytes left by bits, and return 1 if a set bit leaves the top, else
 * 0. bits must be 0 to 8. a shift of 8 moves nothing */
/* @bug a shift of 8 returns an undefined value */
int _lsfts(unsigned char *bytes, int n, short bits);
/* shift bytes left by 1, and return the bit shifted out */
int _lsft(unsigned char *bytes, int n);
/* set the sticky bit, the bit numbered bit counting from 0 at the top, if any
 * bit below it is set */
void _setsbit(unsigned char *bytes, int n, int bit);
/* add from into to. a carry out of the first byte is lost */
void _add(unsigned char *to, const unsigned char *from, int n);
/* store 10^n as an 8-byte fraction and its exponent. n must lie from -6911
 * to 6911 */
void _power(int n, short *exponent, unsigned char *fraction);
/* multiply a by b, each an 8-byte fraction. a gets the product as 9 bytes, and
 * *a_exponent its exponent. the ninth byte holds three bits for _rnd: the two
 * after the product's first 64, and a sticky bit for the rest */
void _mult64(short *a_exponent, unsigned char *a, short b_exponent,
             const unsigned char *b);
/* divide dividend by divisor, each an 8-byte fraction. the quotient replaces
 * divisor as 9 bytes, the last for rounding, with its top bit set unless it is
 * 0. its exponent replaces *divisor_exponent */
void _div64(short *divisor_exponent, unsigned char *divisor,
            short dividend_exponent, unsigned char *dividend);
/* store *word in the four bytes at bytes, most significant first. bytes must
 * not overlap *word */
void _mvito4b(unsigned char *bytes, const unsigned long *word);

#endif
