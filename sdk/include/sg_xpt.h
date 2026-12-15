/* SDK scalar types and Bool */
#ifndef SG_XPT_H
#define SG_XPT_H

typedef unsigned char Uint8;
typedef signed char Sint8;
typedef unsigned short Uint16;
typedef short Sint16;
#if defined(NONMATCHING) && defined(__LP64__)
typedef unsigned int Uint32;
typedef int Sint32;
#else
typedef unsigned long Uint32;
typedef long Sint32;
#endif
typedef int Int;
typedef float Float;
#ifdef NONMATCHING
/* SH4ZAM includes stdbool.h, whose false and true macros would break enum
 * bool. the port takes false and true from stdbool.h instead. Bool
 * stays a word wide, as enum bool is */
#include <stdbool.h>
typedef int Bool;
#else
enum bool { false, true };
typedef enum bool Bool;
#endif
#define FALSE (0)
#define TRUE (1)

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif
