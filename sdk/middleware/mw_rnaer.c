/* the error function the renderers and the sound buffers report to, and the
 * text of the last error */
#include <mw_rna.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

MW_RNA_ERR_FUNC mwg_rna_err_func = NULL;
void *mwg_rna_err_obj = NULL;
char mwg_rna_err_msg[256];

void mwRnaErrEntryFunc(MW_RNA_ERR_FUNC func, void *obj)
{
    if (func == NULL) {
        mwg_rna_err_func = NULL;
        mwg_rna_err_obj = NULL;
    } else {
        mwg_rna_err_func = func;
        mwg_rna_err_obj = obj;
    }
    memset(mwg_rna_err_msg, 0, sizeof(mwg_rna_err_msg));
}

void mwRnaErrCallFunc(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vsprintf(mwg_rna_err_msg, format, args);
    va_end(args);
    if (mwg_rna_err_func != NULL) {
        mwg_rna_err_func(mwg_rna_err_obj, mwg_rna_err_msg);
    }
}
