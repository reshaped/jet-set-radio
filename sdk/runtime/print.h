/* the C runtime's formatter, and the float conversion it calls */
#ifndef RUNTIME_PRINT_H
#define RUNTIME_PRINT_H

#include <stdarg.h>
#include <stdio.h>

/* _fmtout's modes: where its text goes */
enum { PRINT_TO_STREAM, PRINT_TO_STRING };

/* write the text format makes of arguments to destination. return how many
 * bytes it wrote, not counting a string's null.
 *
 * mode is PRINT_TO_STREAM or PRINT_TO_STRING. PRINT_TO_STRING writes the text
 * and a null to the string at destination, and ignores put. PRINT_TO_STREAM
 * hands each byte to put, with the FILE at destination. put gets the byte as
 * a char, so bytes 0x80 to 0xff arrive negative. a byte put refuses with -1
 * goes uncounted, and the formatter skips the rest of its piece. a piece is
 * one fill or zero byte, or the literal text between directives. a
 * conversion's text is a piece too, or several where the formatter adds
 * zeros inside it.
 *
 * PRINT_TO_STREAM returns -1 at once for a FILE that is null, not open, or
 * open for reading but not for update. errno becomes PTRERR, NOTOPN or EBADF
 * respectively. it returns -1 at once for a FILE with _IOERR set too, and
 * leaves errno as it is. once _IOERR is set, the formatter stops before the
 * next directive or literal text. it returns the count so far.
 *
 * its directives depart from ISO C as follows:
 * - %e, %f and %g read a 32-bit double, as callers built with SHC's
 *   -fpu=single or GCC's -m4-single-only pass one. L has no effect.
 * - they give 17 significant digits, then zeros. they round half up: %.2f of
 *   0.125 is 0.13.
 * - %g takes %e's form for an exponent below -4 or above the precision. the
 *   exponent is the value's before rounding: %g of 0.0001f is 1e-04.
 * - %g's precision counts the digits after the point in either form: %g of
 *   123.456f is 123.456001.
 * - an infinity prints as its sign, and a NaN as '*'. either repeats as many
 *   times as the larger of width and precision. a directive that gives no
 *   precision counts 6. negative zero prints as positive zero.
 * - with the space flag ahead of +, a finite float not below zero gets no
 *   sign. a float's sign or space doesn't count toward the width: %8.2f of
 *   -1.5 is "    -1.50".
 * - the 0 flag pads %c, %s and %% too. it pads on the side the - flag picks,
 *   ahead of a 0x and even with a precision. %-05d of 42 is 42000, %#06x of
 *   255 is 000xff and %08.3d of 5 is 00000005. after a sign or space, the
 *   zeros follow it, even with -.
 * - an integer's precision counts its sign, space or 0x. %.3d of -5 is -05,
 *   and %#.5x of 255 is 0x0ff. %#.0o, %+.0d and % .0d of 0 have no text.
 * - %% takes flags and a width, as %c does. %s reads its string to the null,
 *   even with a precision. a '.' without digits leaves the default
 *   precision. %p is %x of the address. %n stores an int, even for %hn.
 * - an invalid directive sets errno to ECSPEC, and the output ends before
 *   it. a width or precision past 512 is invalid, and so is an unknown
 *   conversion. a flag after the 0 flag is read as the conversion. an
 *   invalid %n still stores the count */
/* @bug a * width of INT_MIN passes the 512 limit. %c and %% then pad with
 * 2^31 - 1 fill bytes, and a %s of nonzero length with 2^31 less its length.
 * the count returned wraps past INT_MAX */
/* @bug a directive the format's null cuts short, such as a trailing %, is
 * invalid, and the formatter reads the byte after the null */
/* @bug %#x and %#X of zero with a precision above 1 write a 0, a null and
 * precision - 1 zeros. the formatter then takes the rest of the text as -1
 * bytes long. a string's output passes (size_t)-1 to memcpy, which overruns
 * the destination. a stream's output writes none of it, and goes on with the
 * - flag's padding and the rest of the format */
int _fmtout(int mode, int (*put)(int c, FILE *stream), void *destination,
            const char *format, va_list arguments);

/* format_parts' flags */
enum {
    PRINT_STOP = 1, /* the directive is invalid, and the output ends there */
    PRINT_LEFT = 2, /* the - flag */
    PRINT_ALTERNATE = 4, /* the # flag */
    PRINT_PLUS = 8, /* the + flag */
    PRINT_SPACE = 16, /* the space flag, unless + came first */
    PRINT_G = 32 /* %g or %G, set by _xtostr */
};

/* a directive and the text of its conversion. the formatter writes padding
 * fill bytes before the text, or after it under PRINT_LEFT. it writes the
 * text in three pieces, each followed by its zeros:
 *
 *   the text up to prefix_end, then prefix_zeros zeros
 *   the text from prefix_end up to digits, then digit_zeros zeros
 *   the text from digits to its end, then suffix_zeros zeros */
struct format_parts {
    char flags;
    char fill; /* ' ', '0' for the 0 flag, or an infinity's sign or NaN's '*' */
    short unk_2;
    int width;
    int precision; /* -1 when the directive gives none */
    int length; /* the length modifier, 'h', 'l' or 'L', or ' ' for none */
    char *prefix_end;
    char *digits;
    char *suffix; /* the text's end, where suffix_zeros go. no code reads it */
    int prefix_zeros;
    int digit_zeros;
    int suffix_zeros;
    int padding;
};

/* write the text of a float conversion to text, and advance *arguments past
 * its value. conversion is the directive's letter: 'e', 'E', 'f', 'g' or
 * 'G'. the value is a 32-bit double, as _fmtout's directives take. text needs
 * room for 24 bytes, the null included.
 *
 * parts must hold the directive, with prefix_end and digits at text and the
 * three zero counts 0. _xtostr sets the pointers, the zero counts and padding
 * for _fmtout. it changes precision, and sets PRINT_G for %g and %G. a
 * precision of -1 becomes 6. an infinity or a NaN leaves text empty, and fill
 * becomes the infinity's sign or the NaN's '*'. padding becomes the larger of
 * width and precision. _xtostr returns with FPSCR.PR clear */
void _xtostr(va_list *arguments, char *text, int conversion,
             struct format_parts *parts);

#endif
