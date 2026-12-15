/* LSC's errors: the function that takes them, and the call that formats one
 * and passes it on */
#include <cri_lsc.h>
#include <lsc_err.h>
#include <stdarg.h>
#include <stdio.h>

LSC_ERRFN lsc_err_func = NULL;
void *lsc_err_obj = NULL;
/* the last error's message, which the next one replaces. vsprintf doesn't
 * bound it, so a message must fit 256 bytes with its NUL */
char lsc_err_msg[256];

void LSC_EntryErrFunc(LSC_ERRFN func, void *obj)
{
    if (func == NULL) {
        lsc_err_func = NULL;
        lsc_err_obj = NULL;
        return;
    }
    lsc_err_func = func;
    lsc_err_obj = obj;
}

void LSC_CallErrFunc(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsprintf(lsc_err_msg, format, args);
    va_end(args);
    if (lsc_err_func != NULL) {
        lsc_err_func(lsc_err_obj, lsc_err_msg);
    }
}
