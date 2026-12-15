/* the C runtime's streams and formatted output */
#ifndef STDIO_H
#define STDIO_H
#include <stdarg.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

/* SHC's stream. nothing reads a field of it but _ioflag1 */
typedef struct _iobuf {
    unsigned char *_bufptr;
    long _bufcnt;
    unsigned char *_bufbase;
    long _buflen;
    char _ioflag1;
    char _ioflag2;
    char _iofd;
} FILE;

/* _ioflag1's bits. a stream with none of the first three set isn't open.
 * nothing reads _IOUNBUF or _IOBGBUF */
#define _IOREAD 1 /* open for reading */
#define _IOWRITE 2 /* open for writing */
#define _IORW 4 /* open for update */
#define _IOUNBUF 8
#define _IOBGBUF 16
#define _IOERR 64 /* an I/O error */

/* _ioflag2's bits */
#define _UNGTC 1
#define _IOLINBUF 2

#define _NFILE 20
#define BUFSIZ 512
#define EOF (-1)

int _flshbuf(int c, FILE *stream);
void _alocbuf(FILE *stream);

int fputc(int c, FILE *stream);
int fprintf(FILE *stream, const char *format, ...);
/* sprintf and vsprintf write s through _fmtout. runtime/print.h gives its
 * contract, and where its directives depart from ISO C */
int sprintf(char *s, const char *format, ...);
int vsprintf(char *s, const char *format, va_list args);
int sscanf(const char *s, const char *format, ...);

#endif
