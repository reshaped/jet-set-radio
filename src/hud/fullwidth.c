#include "hud/digits.h"

void format_fullwidth(int number, char *text)
{
    DigitSet glyphs = fullwidth_numbers;
#ifdef NONMATCHING
    int negative = (number < 0);
    unsigned mag = negative ? (0U - (unsigned)number) : (unsigned)number;
    unsigned tmp = mag;
    int digits = 1;
    int i = 0;

    while (tmp >= 10U) {
        tmp /= 10U;
        ++digits;
    }
    if (negative) {
        text[i++] = glyphs.chars[FULLWIDTH_SIGN_INDEX][0];
        text[i++] = glyphs.chars[FULLWIDTH_SIGN_INDEX][1];
    }
    i += digits * 2;
    text[i--] = 0;
    while (digits-- > 0) {
        unsigned digit = mag % 10U;
        mag /= 10U;
        text[i--] = glyphs.chars[digit][1];
        text[i--] = glyphs.chars[digit][0];
    }
#else
    int negative, digits, place, i, digit;

    if (number >= 0) {
        negative = 0;
    } else {
        number = -number;
        negative = 1;
    }
    for (digits = 0, place = 1; number >= place; ++digits) {
        int next = place << 2;
        next += place;
        next <<= 1;
        place = next;
    }
    if (!number) {
        digits = 1;
    }
    i = 0;
    if (negative == 1) {
        text[i++] = glyphs.chars[FULLWIDTH_SIGN_INDEX][0];
        text[i++] = glyphs.chars[FULLWIDTH_SIGN_INDEX][1];
    }
    i += digits * 2;
    text[i--] = 0;
    /* @bug the loop runs until i passes 0, not until the digits end. for a
     * negative number it writes a fullwidth 0 over the minus sign */
    while (i > 0) {
        digit = number % 10;
        number /= 10;
        text[i--] = glyphs.chars[digit][1];
        text[i--] = glyphs.chars[digit][0];
    }
#endif
}
