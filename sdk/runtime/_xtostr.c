/* the formatter's float conversions: %e, %E, %f, %g and %G */
#include <multiprec.h>
#include <stdarg.h>
#include <string.h>

#include "runtime/print.h"

extern int _xti(long double value, int digits, unsigned char *integer,
                int *scale, signed char *sign);
extern void _its(unsigned char *value, char *digits, int n);

#define DEFAULT_PRECISION 6

/* how many significant digits _xti rounds a value to, and _its writes */
#define SIGNIFICANT_DIGITS 17

static void round_digits(char *digits, int position);

void _xtostr(va_list *arguments, char *text, int conversion,
             struct format_parts *parts)
{
    long double value;
    int scale;
    signed char sign;
    unsigned char magnitude[8];
    char digits[32];
    char *begin;
    char *lead;
    char *low;
    char *high;
    char *sign_end;
    char *end;
    char swap;
    char sign_flags;
    int status;
    int length;
    int count;
    int position;
    int exponent;
    int source;
    int skip;
    int i;
    int j;

    /* the caller passes a 32-bit double. SHC builds this file without
     * -fpu=single, so double is 64 bits here. the original reads the argument
     * as a float instead. va_arg must name a promoted type, so the port reads a
     * double */
#ifdef NONMATCHING
    value = va_arg(*arguments, double);
#else
    value = va_arg(*arguments, float);
#endif
    if (0) {
        value = value * value;
    }
    if (parts->precision == -1) {
        parts->precision = DEFAULT_PRECISION;
    }
    begin = text;
    digits[0] = '0';
    if (value != 0.0) {
        status = _xti(value, SIGNIFICANT_DIGITS, magnitude, &scale, &sign);
        if (status != 0) {
            *text = '\0';
            if (parts->precision > parts->width) {
                parts->padding = parts->precision;
            } else {
                parts->padding = parts->width;
            }
            switch (status) {
            case XTI_POSITIVE_INFINITY:
                parts->fill = '+';
                break;
            case XTI_NEGATIVE_INFINITY:
                parts->fill = '-';
                break;
            default:
                parts->fill = '*';
                break;
            }
            return;
        }
        _its(magnitude, digits + 1, SIGNIFICANT_DIGITS);
    } else {
        sign = 1;
        digits[1] = '\0';
    }
    /* _its writes the digits least significant first, so the zeros at the
     * front are the value's low zeros. dropping each one raises scale by 1 */
    for (i = 1; digits[i] == '0'; i++) {
    }
    if (i > 1) {
        length = strlen(digits + i);
        scale += i - 1;
        for (j = 1; j <= length; j++, i++) {
            digits[j] = digits[i];
        }
        digits[j] = '\0';
    }
    length = strlen(lead = digits + 1);
    for (i = 0, high = lead + length - 1, low = lead; i < length / 2; i++) {
        swap = *low;
        *low = *high;
        *high = swap;
        high--;
        low++;
    }
    if (length == 0) {
        *lead = '0';
        length = 1;
        scale = 0;
    }
    if (conversion == 'g' || conversion == 'G') {
        parts->flags |= PRINT_G;
        exponent = scale + length - 1;
        if (exponent < -4 || exponent > parts->precision) {
            conversion -= 2; /* 'g' to 'e', and 'G' to 'E' */
        } else {
            conversion = 'f';
        }
    }
    if (sign == 1) {
        sign_flags = parts->flags & (PRINT_PLUS | PRINT_SPACE);
        switch (sign_flags) {
        case PRINT_PLUS:
            *text++ = '+';
            break;
        case PRINT_SPACE:
            *text++ = ' ';
            break;
        }
    } else {
        *text++ = '-';
    }
    /* each form below adds up in count the length it compares with the
     * width. count leaves out the sign or space, and the 0 flag's zeros go
     * after that byte, at sign_end */
    sign_end = begin + 1;
    if (conversion == 'f') {
        if (scale >= 0) {
            for (i = 0, low = lead; i < length; i++) {
                *text++ = *low++;
            }
            parts->digits = text;
            parts->digit_zeros = scale;
            count = 0;
            if ((!(parts->flags & PRINT_G) && parts->precision > 0) ||
                (parts->flags & PRINT_ALTERNATE)) {
                *text++ = '.';
                count++;
            }
            if (!(parts->flags & PRINT_G) ||
                ((parts->flags & PRINT_G) != 0 &&
                 (parts->flags & PRINT_ALTERNATE))) {
                parts->suffix = text;
                parts->suffix_zeros = parts->precision;
                count += parts->precision;
            }
            count += scale;
            count += length;
            if ((*begin == '+' || *begin == '-' || *begin == ' ') &&
                parts->width > count && parts->fill == '0') {
                parts->prefix_end = sign_end;
                parts->prefix_zeros = parts->width - count;
                parts->padding = 0;
            } else if (parts->width > count) {
                parts->padding = parts->width - count;
            } else {
                parts->padding = 0;
            }
        } else {
            scale += length;
            position = scale + parts->precision;
            if (position < length && position >= 0) {
                round_digits(digits, position + 1);
            }
            if (scale > 0) {
                if (digits[0] == '0') {
                    source = 1;
                    skip = 1;
                } else {
                    length++;
                    source = 0;
                    skip = 0;
                    scale++;
                }
                count = 0;
                while (scale > 0) {
                    *text++ = digits[source];
                    source++;
                    scale--;
                    count++;
                }
                *text++ = '.';
                count++;
                while (source - skip < length && parts->precision > 0) {
                    *text++ = digits[source++];
                    parts->precision--;
                    count++;
                }
                if (!(parts->flags & PRINT_G) ||
                    ((parts->flags & PRINT_G) != 0 &&
                     (parts->flags & PRINT_ALTERNATE))) {
                    count += parts->precision;
                    parts->digits = text;
                    parts->digit_zeros = parts->precision;
                } else if (text[-1] == '0') {
                    while (text[-1] == '0') {
                        text--;
                        count--;
                    }
                }
                if (!(parts->flags & PRINT_ALTERNATE) && text[-1] == '.' &&
                    (parts->digit_zeros == 0 || (parts->flags & PRINT_G))) {
                    count = count - parts->digit_zeros - 1;
                    text--;
                    parts->digit_zeros = 0;
                    parts->digits = begin;
                }
                if ((*begin == '+' || *begin == '-' || *begin == ' ') &&
                    parts->width > count && parts->fill == '0') {
                    parts->prefix_end = sign_end;
                    parts->prefix_zeros = parts->width - count;
                    parts->padding = 0;
                } else if (parts->width > count) {
                    parts->padding = parts->width - count;
                } else {
                    parts->padding = 0;
                }
                if (parts->digits == begin) {
                    parts->digits = parts->prefix_end;
                }
            } else {
                if (digits[0] == '0') {
                    source = 1;
                    skip = 1;
                } else {
                    source = 0;
                    skip = 0;
                    scale++;
                    length++;
                }
                if (scale > 0) {
                    source = 1;
                    *text++ = digits[0];
                } else {
                    *text++ = '0';
                }
                count = 1;
                *text++ = '.';
                count++;
                if (scale < 0) {
                    parts->digits = text;
                    if (parts->precision > -scale) {
                        parts->digit_zeros = -scale;
                        count -= scale;
                    } else {
                        parts->digit_zeros = parts->precision;
                        count += parts->precision;
                    }
                    parts->precision += scale;
                }
                while (source - skip < length && parts->precision > 0) {
                    *text++ = digits[source];
                    count++;
                    source++;
                    parts->precision--;
                }
                if (!(parts->flags & PRINT_G) ||
                    ((parts->flags & PRINT_G) != 0 &&
                     (parts->flags & PRINT_ALTERNATE))) {
                    if (parts->precision > 0) {
                        parts->suffix = text;
                        parts->suffix_zeros = parts->precision;
                        count += parts->precision;
                    }
                } else if (text[-1] == '0') {
                    while (text[-1] == '0') {
                        text--;
                        count--;
                    }
                }
                if (!(parts->flags & PRINT_ALTERNATE) && text[-1] == '.' &&
                    ((parts->digit_zeros == 0 && parts->suffix_zeros == 0) ||
                     (parts->flags & PRINT_G))) {
                    count =
                        count - parts->digit_zeros - parts->suffix_zeros - 1;
                    parts->suffix_zeros = 0;
                    parts->digit_zeros = 0;
                    text--;
                    parts->digits = begin;
                    parts->suffix = NULL;
                }
                if ((*begin == '+' || *begin == '-' || *begin == ' ') &&
                    parts->width > count && parts->fill == '0') {
                    parts->prefix_end = sign_end;
                    parts->prefix_zeros = parts->width - count;
                    parts->padding = 0;
                } else if (parts->width > count) {
                    parts->padding = parts->width - count;
                } else {
                    parts->padding = 0;
                }
                if (parts->digits == begin) {
                    parts->digits = parts->prefix_end;
                }
            }
        }
    } else {
        if (parts->precision + 1 < length) {
            round_digits(digits, parts->precision + 2);
        }
        if (digits[0] == '0') {
            skip = 1;
        } else {
            skip = 0;
            scale--;
            length++;
        }
        scale += length - skip;
        *text++ = digits[skip];
        source = skip;
        count = 1;
        if (0) {
            count = skip;
        }
        source++;
        count++;
        *text++ = '.';
        while (source <= length && parts->precision > 0) {
            *text++ = digits[source];
            count++;
            source++;
            parts->precision--;
        }
        if (!(parts->flags & PRINT_G) || ((parts->flags & PRINT_G) != 0 &&
                                          (parts->flags & PRINT_ALTERNATE))) {
            parts->digits = text;
            parts->digit_zeros = parts->precision;
            count += parts->precision;
        } else if (text[-1] == '0') {
            while (text[-1] == '0') {
                text--;
                count--;
            }
        }
        if (!(parts->flags & PRINT_ALTERNATE) && text[-1] == '.' &&
            (parts->digit_zeros == 0 || (parts->flags & PRINT_G))) {
            count = count - parts->digit_zeros - 1;
            text--;
            parts->digits = begin;
            parts->digit_zeros = 0;
        }
        if (conversion == 'e') {
            *text++ = 'e';
        } else {
            *text++ = 'E';
        }
        count++;
        if (scale >= 0) {
            *text++ = '+';
        } else {
            *text++ = '-';
            scale = -scale;
        }
        count++;
        if (scale >= 100) {
            text += 2;
            count += 3;
        } else {
            *text++ = '0';
            *text = '0';
            count += 2;
        }
        /* text is at the exponent's last digit, and the loop writes the
         * digits from there back. an exponent under 10 keeps the leading 0
         * written above */
        end = text + 1;
        while (scale > 0) {
            *text-- = (scale % 10) + '0';
            scale = scale / 10;
        }
        text = end;
        if ((*begin == '+' || *begin == '-' || *begin == ' ') &&
            parts->width > count && parts->fill == '0') {
            parts->prefix_end = sign_end;
            parts->prefix_zeros = parts->width - count;
            parts->padding = 0;
        } else if (parts->width > count) {
            parts->padding = parts->width - count;
        } else {
            parts->padding = 0;
        }
        if (parts->digits == begin) {
            parts->digits = parts->prefix_end;
        }
    }
    *text = '\0';
}

/* round the digits before digits[position] half up, by that digit alone. a
 * carry can reach digits[0], the spare '0' ahead of the first digit */
static void round_digits(char *digits, int position)
{
    if (digits[position] > '4') {
        digits[position] = '0';
        position--;
        digits[position]++;
        for (; position > 0; position--) {
            if (digits[position] > '9') {
                digits[position] -= 10;
                *(digits + position - 1) += 1;
            }
        }
        if (digits[1] > '9') {
            digits[1] -= 10;
            digits[0]++;
        }
    }
}
