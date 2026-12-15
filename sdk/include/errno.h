/* errno's values in the C runtime. the game's runtime sets each value that has
 * a comment, when its comment says. it sets none of the others.
 *
 * an integer division by 0 sets errno to 1102, which has no name here */
#ifndef ERRNO_H
#define ERRNO_H

/* a math function's infinite result, or an infinity given to _log10 */
#define ERANGE 1100
#define EDOM 1101 /* a math function's result that is a NaN */
#define ESTRN 1104
#define PTRERR 1106 /* a null FILE */
#define ETLN 1202
#define EEXP 1204
#define EEXPN 1206
#define ENUM 1208 /* a NaN given to _log10 */
#define EFLOATO 1210
#define EFLOATU 1220
#define EDBLO 1250
#define EDBLU 1260
#define ELDBLO 1270
#define ELDBLU 1280
#define NOTOPN 1300 /* a FILE that is not open */
#define EBADF 1302 /* a print to a FILE open only for reading */
/* a print format's invalid directive, or a width or precision over 512 */
#define ECSPEC 1304

extern volatile int _errno;
#define errno _errno

#endif
