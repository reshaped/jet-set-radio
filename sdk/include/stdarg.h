/* the C runtime's variable argument lists */
#ifndef STDARG_H
#define STDARG_H

#ifdef NONMATCHING
/* the port takes its compiler's own list, since GCC can pass unnamed
 * arguments in registers. SHC passes them all on the stack, where the
 * macros below walk them */
typedef __builtin_va_list va_list;

#define va_start(ap, param) __builtin_va_start(ap, param)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#else
typedef char *va_list;

/* point ap at the argument after param. each argument takes whole four-byte
 * slots */
#define va_start(ap, param)                                                    \
    (void)((ap) = (int)((char *)&(param) + sizeof(param)) % 4U                 \
                      ? (char *)&(param) + (((sizeof(param) / 4U) + 1U) * 4U)  \
                      : (char *)&(param) + sizeof(param))
/* the next argument, as type, with ap advanced past its slots */
#define va_arg(ap, type)                                                       \
    ((ap) = (int)((ap) + sizeof(type)) % 4U                                    \
                ? (ap) + (((sizeof(type) / 4U) + 1U) * 4U)                     \
                : (ap) + sizeof(type),                                         \
     *(type *)((int)((ap) - sizeof(type)) % 4U                                 \
                   ? (ap) - (((sizeof(type) / 4U) + 1U) * 4U)                  \
                   : (ap) - sizeof(type)))
#define va_end(ap)
#endif

#endif
