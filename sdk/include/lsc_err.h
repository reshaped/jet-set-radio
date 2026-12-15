/* LSC's error reports */
#ifndef LSC_ERR_H
#define LSC_ERR_H
#include <cri_lsc.h>

/* the function LSC_EntryErrFunc was given, or null, and the obj it is
 * passed */
extern LSC_ERRFN lsc_err_func;
extern void *lsc_err_obj;
/* the text of the last error */
extern char lsc_err_msg[256];

/* format an error's text as sprintf does, into lsc_err_msg. then pass it to
 * the function LSC_EntryErrFunc was given, if any. nothing bounds the text:
 * it must fit lsc_err_msg with its terminator */
void LSC_CallErrFunc(const char *format, ...);

#endif
