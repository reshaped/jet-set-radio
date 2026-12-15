/* the C runtime's general utilities */
#ifndef STDLIB_H
#define STDLIB_H

#ifndef SIZE_T_DEFINED
#define SIZE_T_DEFINED
#ifdef NONMATCHING
#include <stddef.h>
#else
typedef unsigned long size_t;
#endif
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

/* the largest result rand gives */
#define RAND_MAX 32767

/* before any srand, rand gives the sequence of srand(0). ISO C gives that
 * of srand(1) */
int rand(void);
void srand(unsigned int seed);
void *calloc(size_t nmemb, size_t size);
void *malloc(size_t size);
void free(void *ptr);
void *realloc(void *ptr, size_t size);

int atoi(const char *nptr);
long strtol(const char *nptr, char **endptr, int base);

#endif
