/* the formatter under sprintf and vsprintf */
#include <ctype.h>
#include <errno.h>
#include <machine.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "runtime/print.h"

/* FPSCR's PR bit, which has the FPU work in double precision */
#define FPSCR_PR 0x80000

/* the largest width and the largest precision a directive may give */
#define MAX_WIDTH 512
#define MAX_PRECISION 512

/* where _fmtout's text goes */
struct output_cursor {
    int mode; /* PRINT_TO_STREAM or PRINT_TO_STRING */
    void *destination; /* the FILE, or the string's next byte */
    int count; /* the bytes written so far */
    int (*put)(int c, FILE *stream); /* set for PRINT_TO_STREAM alone */
};

static void integer_text(long value, char *text, int conversion,
                         struct format_parts *parts);
static void emit_text(const char *text, int length,
                      struct output_cursor *output);
static void terminate_text(struct output_cursor *output);
static int output_error(struct output_cursor *output);

int _fmtout(int mode, int (*put)(int c, FILE *stream), void *destination,
            const char *format, va_list arguments)
{
    struct output_cursor output_storage;
    struct format_parts parts_storage;
    char buffer[128];
    char *buffer_start;
    int length;
    char zero;
    char *text;
    const char *end;
    int *count_target;
    int digit;
    int emitted;
    int segment;
    int fpscr;
    struct output_cursor *output = &output_storage;
    struct format_parts *parts = &parts_storage;

#ifdef NONMATCHING
    /* %n and an invalid conversion leave text and length unset, and skip the
     * output that reads them. GCC can't see that and warns, so the port sets
     * both first */
    text = buffer;
    length = 0;
#endif
    output->mode = PRINT_TO_STREAM;
    output->destination = NULL;
    output->count = 0;
    parts->flags = 0;
    parts->fill = 0;
    parts->unk_2 = 0;
    parts->width = 0;
    parts->precision = 0;
    parts->prefix_end = NULL;
    parts->digits = NULL;
    parts->suffix = NULL;
    parts->prefix_zeros = 0;
    parts->digit_zeros = 0;
    parts->suffix_zeros = 0;
    parts->padding = 0;
    if (mode == PRINT_TO_STREAM) {
        if (destination == NULL) {
            errno = PTRERR;
            return -1;
        }
        if (!(((FILE *)destination)->_ioflag1 & (_IOREAD | _IOWRITE | _IORW))) {
            errno = NOTOPN;
            return -1;
        }
        if (!(((FILE *)destination)->_ioflag1 & _IORW) &&
            (((FILE *)destination)->_ioflag1 & _IOREAD)) {
            errno = EBADF;
            return -1;
        }
        if (0) {
            mode = (int)put;
        }
        output->put = put;
    }
    output->mode = mode;
    output->destination = destination;
    output->count = 0;
    parts->flags = 0;
    zero = '0';
    if (output_error(output)) {
        return -1;
    }
    buffer_start = &buffer[0];
    /* @bug a directive the format's null cuts short, such as a trailing %,
     * moves format past the null. this test then reads the byte after it */
    while (*format && !output_error(output) && !(parts->flags & PRINT_STOP)) {
        if (*format == '%') {
            format++;
            parts->flags = 0;
            parts->prefix_end = buffer;
            parts->digits = buffer;
            parts->suffix = NULL;
            parts->prefix_zeros = 0;
            parts->digit_zeros = 0;
            parts->suffix_zeros = 0;
            parts->padding = 0;
            while (*format == '-' || *format == '+' || *format == ' ' ||
                   *format == '#') {
                switch (*format) {
                case '-':
                    parts->flags |= PRINT_LEFT;
                    break;
                case '+':
                    parts->flags |= PRINT_PLUS;
                    break;
                case ' ':
                    if (!(parts->flags & PRINT_PLUS)) {
                        parts->flags |= PRINT_SPACE;
                    }
                    break;
                case '#':
                    parts->flags |= PRINT_ALTERNATE;
                    break;
                }
                format++;
            }
            parts->fill = ' ';
            if (*format == '0') {
                parts->fill = '0';
                format++;
            }
            parts->width = 0;
            if (*format == '*') {
                parts->width = va_arg(arguments, int);
                if (parts->width < 0) {
                    parts->flags |= PRINT_LEFT;
                    /* @bug negating INT_MIN gives INT_MIN, which passes the
                     * MAX_WIDTH check. %c and %% then pad with 2^31 - 1 fill
                     * bytes, and a %s of nonzero length with 2^31 less its
                     * length */
                    parts->width = -(unsigned int)parts->width;
                }
                if (parts->width > MAX_WIDTH) {
                    parts->flags |= PRINT_STOP;
                    errno = ECSPEC;
                }
                format++;
            }
            if (_ctype[(unsigned char)*format] & _DIGIT) {
                parts->width = 0;
                while (_ctype[(unsigned char)*format] & _DIGIT) {
                    digit = *format - '0';
                    if ((MAX_WIDTH - digit) / 10 >= parts->width) {
                        parts->width = (parts->width * 10) + digit;
                    } else {
                        parts->flags |= PRINT_STOP;
                        errno = ECSPEC;
                    }
                    format++;
                }
            }
            parts->precision = -1;
            if (*format == '.') {
                if (*++format == '*') {
                    parts->precision = va_arg(arguments, int);
                    if (parts->precision < 0) {
                        parts->precision = -1;
                    }
                    if (parts->precision > MAX_PRECISION) {
                        parts->flags |= PRINT_STOP;
                        errno = ECSPEC;
                    }
                    format++;
                }
                if (_ctype[(unsigned char)*format] & _DIGIT) {
                    parts->precision = 0;
                    while (_ctype[(unsigned char)*format] & _DIGIT) {
                        digit = *format - '0';
                        if ((MAX_PRECISION - digit) / 10 >= parts->precision) {
                            parts->precision = (parts->precision * 10) + digit;
                        } else {
                            parts->flags |= PRINT_STOP;
                            errno = ECSPEC;
                        }
                        format++;
                    }
                }
            }
            parts->length = ' ';
            if (*format == 'h' || *format == 'l' || *format == 'L') {
                parts->length = (int)*format;
                format++;
            }
            switch (*format) {
            case 'd':
            case 'i':
            case 'o':
            case 'u':
            case 'x':
            case 'X': {
                long value;

                if (parts->length == 'l') {
                    value = va_arg(arguments, long);
                } else if (parts->length == 'h') {
                    if (*format == 'u' || *format == 'X' || *format == 'x' ||
                        *format == 'o') {
                        value = (unsigned short)va_arg(arguments, int);
                    } else {
                        value = (short)va_arg(arguments, int);
                    }
                } else {
                    if (*format == 'u' || *format == 'X' || *format == 'x' ||
                        *format == 'o') {
                        value = va_arg(arguments, unsigned int);
                    } else {
                        value = va_arg(arguments, int);
                    }
                }
                if (parts->precision == -1) {
                    parts->precision = 1;
                }
                integer_text(value, buffer, *format, parts);
                text = buffer;
                length = strlen(text);
                break;
            }
            case 'f':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
                _xtostr(&arguments, buffer, *format, parts);
                /* clear FPSCR.PR, for single precision, though _xtostr
                 * returns with it clear */
                fpscr = get_fpscr();
                fpscr = fpscr & ~FPSCR_PR;
                set_fpscr(fpscr);
                text = buffer;
                length = strlen(text);
                break;
            case 'c':
                *buffer_start = va_arg(arguments, int);
                text = buffer;
                length = 1;
                parts->digits = buffer;
                parts->digit_zeros = 0;
                /* the subtraction is unsigned, so an INT_MIN width wraps as on
                 * the SH-4 rather than overflowing. %s and %% pad the same
                 * way */
                parts->padding = (int)((unsigned int)parts->width - 1);
                break;
            case 's':
                text = va_arg(arguments, char *);
                length = strlen(text);
                if (parts->precision != -1 && parts->precision < length) {
                    length = parts->precision;
                }
                parts->digits = buffer;
                parts->digit_zeros = 0;
                parts->padding = (int)((unsigned int)parts->width - length);
                break;
            case 'p': {
                long value = (long)va_arg(arguments, void *);

                if (parts->precision == -1) {
                    parts->precision = 1;
                }
                integer_text(value, buffer, 'x', parts);
                text = buffer;
                length = strlen(text);
                break;
            }
            case 'n':
                count_target = va_arg(arguments, int *);
                *count_target = output->count;
                break;
            case '%':
                *buffer_start = '%';
                text = buffer;
                length = 1;
                parts->digits = buffer;
                parts->digit_zeros = 0;
                parts->padding = (int)((unsigned int)parts->width - 1);
                break;
            default:
                errno = ECSPEC;
                parts->flags |= PRINT_STOP;
                break;
            }
            if (*format != 'n' && !(parts->flags & PRINT_STOP)) {
                if (!(parts->flags & PRINT_LEFT) && parts->padding > 0) {
                    while (parts->padding > 0) {
                        emit_text(&parts->fill, 1, output);
                        parts->padding--;
                    }
                }
                if (parts->prefix_zeros == 0 && parts->digit_zeros == 0 &&
                    parts->suffix_zeros == 0) {
                    emit_text(text, length, output);
                } else {
                    segment = parts->prefix_end - text;
                    emitted = segment;
                    if (segment > 0) {
                        emit_text(text, segment, output);
                    }
                    while (parts->prefix_zeros > 0) {
                        emit_text(&zero, 1, output);
                        parts->prefix_zeros--;
                    }
                    segment = parts->digits - parts->prefix_end;
                    emitted += segment;
                    if (segment > 0) {
                        emit_text(parts->prefix_end, segment, output);
                    }
                    while (parts->digit_zeros > 0) {
                        emit_text(&zero, 1, output);
                        parts->digit_zeros--;
                    }
                    emit_text(parts->digits, length - emitted, output);
                    while (parts->suffix_zeros > 0) {
                        emit_text(&zero, 1, output);
                        parts->suffix_zeros--;
                    }
                }
                if ((parts->flags & PRINT_LEFT) && parts->padding > 0) {
                    while (parts->padding > 0) {
                        emit_text(&parts->fill, 1, output);
                        parts->padding--;
                    }
                }
            }
            format++;
        } else {
            for (end = format; *end != '\0' && *end != '%'; end++) {
            }
            emit_text(format, end - format, output);
            format = end;
        }
    }
    terminate_text(output);
    return output->count;
}

/* write value to text as conversion directs, with %p as x. the text is a
 * sign, space or 0x, then the digits and a null. parts->digits gets where
 * zeros go, past any sign, space, 0x or %#o's leading 0. parts->digit_zeros
 * gets the zeros that bring the text up to the precision. with a sign or
 * space and the 0 flag, they bring it up to the width too. parts->padding
 * gets the fill bytes the width asks for otherwise */
static void integer_text(long value, char *text, int conversion,
                         struct format_parts *parts)
{
    char *start;
    int digits;
    int total;
    int effective;
    int radix;
    unsigned long magnitude;
    char reversed[12];
    int i;
    int pending;

#ifdef NONMATCHING
    /* a conversion the switch doesn't name leaves radix unset. no caller
     * passes one. GCC can't see that and warns, so the port sets it first */
    radix = 10;
#endif
    start = text;
    *start = '\0';
    switch (conversion) {
    case 'd':
    case 'i':
    case 'u':
        radix = 10;
        break;
    case 'o':
        radix = 8;
        break;
    case 'x':
    case 'X':
        radix = 16;
        break;
    }
    if ((conversion == 'd' || conversion == 'i') && value < 0) {
        magnitude = -(unsigned long)value;
    } else {
        magnitude = value;
    }
    digits = 0;
    total = 0;
    if (magnitude == 0 && parts->precision != 0) {
        reversed[0] = '0';
        digits = 1;
    } else {
        while (magnitude > 0) {
            reversed[digits] = magnitude % radix;
            if (reversed[digits] <= 9) {
                reversed[digits] += '0';
            } else if (conversion == 'x') {
                reversed[digits] += 'a' - 10;
            } else {
                reversed[digits] += 'A' - 10;
            }
            magnitude = magnitude / radix;
            digits++;
        }
    }
    if (parts->flags & PRINT_ALTERNATE) {
        switch (conversion) {
        case 'o':
            if (value != 0) {
                reversed[digits++] = '0';
            }
            break;
        case 'x':
        case 'X':
            if (value != 0) {
                *text++ = '0';
                *text++ = conversion;
                total = 2;
            }
            break;
        }
    }
    pending = digits;
    total += digits;
    if ((conversion == 'd' || conversion == 'i') &&
        (parts->precision != 0 || value != 0)) {
        if (value >= 0) {
            if (parts->flags & PRINT_PLUS) {
                total++;
                *text++ = '+';
            } else if (parts->flags & PRINT_SPACE) {
                total++;
                *text++ = ' ';
            }
        } else {
            total++;
            *text++ = '-';
        }
    }
    if (*start == '+' || *start == '-' || *start == ' ') {
        parts->digits = start + 1;
    } else if (parts->flags & PRINT_ALTERNATE) {
        switch (conversion) {
        case 'X':
        case 'x':
            /* @bug zero gets no 0x, but digits still skips two bytes, the 0
             * and the null. with a precision above 1, _fmtout writes both,
             * and then gives emit_text a length of -1 */
            parts->digits = start + 2;
            break;
        case 'o':
            parts->digits = start + 1;
            break;
        default:
            break;
        }
    } else {
        parts->digits = start;
    }
    if (parts->precision > total) {
        effective = parts->precision;
        parts->digit_zeros = parts->precision - total;
    } else {
        effective = total;
        parts->digit_zeros = 0;
    }
    if ((*start == '+' || *start == '-' || *start == ' ') &&
        parts->width > effective && parts->fill == '0') {
        parts->digit_zeros += parts->width - effective;
        parts->padding = 0;
    } else if (parts->width > effective) {
        parts->padding = parts->width - effective;
    } else {
        parts->padding = 0;
    }
    for (i = pending - 1; i >= 0;) {
        *text++ = reversed[i--];
    }
    *text = '\0';
}

/* write length bytes from text, and count them. a stream stops at the first
 * byte put refuses with -1, and counts none from there */
static void emit_text(const char *text, int length,
                      struct output_cursor *output)
{
    int i;

    if (output->mode == PRINT_TO_STRING) {
        memcpy(output->destination, text, length);
        output->destination = (char *)output->destination + length;
        output->count += length;
    } else {
        for (i = 0; i < length; i++) {
            if (output->put(*text++, output->destination) == -1) {
                return;
            }
            output->count++;
        }
    }
}

static void terminate_text(struct output_cursor *output)
{
    if (output->mode == PRINT_TO_STRING) {
        *(char *)output->destination = '\0';
    }
}

/* the stream's _IOERR bit, or 0 for a string */
static int output_error(struct output_cursor *output)
{
    if (output->mode == PRINT_TO_STRING) {
        return 0;
    }
    return ((FILE *)output->destination)->_ioflag1 & _IOERR;
}
