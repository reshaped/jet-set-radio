#ifndef JGR_DIGITS_H
#define JGR_DIGITS_H

enum { FULLWIDTH_SIGN_INDEX = 10 };
enum DigitStyle { DIGITS_TOTAL, DIGITS_POINTS, DIGITS_TIME };
enum DigitSeparator { DIGITS_MULTIPLY, DIGITS_PLUS };

typedef struct {
    char *chars[FULLWIDTH_SIGN_INDEX + 1];
} DigitSet;

/* chars[n] is digit n in Shift-JIS, two bytes and a NUL, and
 * chars[FULLWIDTH_SIGN_INDEX] is the minus sign */
extern DigitSet fullwidth_numbers;

/* draw a nonnegative value's digits at scale from style's bank. each digit's
 * cell is as wide as the bank's 0 glyph. x is the left edge for draw_digits,
 * the right edge for draw_aligned_digits and the center for
 * draw_centered_digits. draw_separated_digits draws separator's glyph at x
 * and the digits after it */
void draw_digits(float x, float y, float z, int value, float scale, int style);
void draw_aligned_digits(float x, float y, float z, int value, float scale,
                         int style);
void draw_centered_digits(float x, float y, float z, int value, float scale,
                          int style);
void draw_separated_digits(float x, float y, float z, int value, float scale,
                           int style, int separator);
/* the size draw_digits gives value. *width is the digit count times the 0
 * glyph's width at scale. *height is the 0 glyph's height at scale. each
 * scaled size is truncated to int before the multiply */
void measure_digits(int value, float scale, int style, int *width, int *height);

/* draw ticks as seconds, rounded to the hundredth, with x at the right
 * edge. the tenths and hundredths are smaller, on the whole seconds'
 * baseline. style must be DIGITS_TIME, the one bank with a decimal point */
void draw_time_digits(float x, float y, float z, int ticks, float scale,
                      int style);

/* split_digits fills digits[0] to digits[count - 1] with the digits of value's
 * magnitude, ones first. it writes -1 past the highest digit, and digits[0] is
 * 0 for a value of 0. split_time puts the hundredths in digits[0] and the
 * tenths in digits[1]. digits[2] gets the DIGITS_TIME bank's slot for the
 * decimal point. the whole seconds follow as split_digits writes them. count
 * must be at least 1 for split_digits and 4 for split_time */
void split_digits(int value, signed char *digits, int count);
void split_time(float seconds, signed char *digits, int count);

/* write number into text as two-byte Shift-JIS digits ending in a NUL.
 * text needs two bytes a digit, two more for a minus sign and one for the
 * NUL. the port writes any int in 23 bytes */
/* @bug the original writes a fullwidth 0 over a negative number's minus
 * sign */
void format_fullwidth(int number, char *text);

#endif
