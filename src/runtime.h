#ifndef JGR_RUNTIME_H
#define JGR_RUNTIME_H

/* the host tests' <stdio.h> may define sprintf as a macro, which this
 * declaration would then expand */
#ifndef sprintf
int sprintf(char *text, const char *format, ...);
#endif
/* CodeWarrior's string copy, through the terminating null. it returns
 * nothing a caller can use, since the routine never sets R0 */
char *__strcpy(char *dst, const char *src);
/* a number from 0 to 32767 */
int rand(void);
void srand(unsigned seed);
/* rand() / RAND_RANGE lies in [0, 1) */
#define RAND_RANGE 32768.0F
/* every SH-4 build compiles double as a float. the image's fabs and fabsf
 * are one routine, and its ceil takes and returns a float */
float fabsf(float value);
double fabs(double value);
double ceil(double value);

#endif
