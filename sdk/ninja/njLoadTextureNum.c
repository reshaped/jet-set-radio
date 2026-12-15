#include <ninja.h>

Sint32 njLoadTextureNum(Uint32 n)
{
    Sint32 result;

    njInitTextureErrStat();
    /* result holds the value only to return it, which adds nothing in C.
     * this spelling builds the original's code */
    result = njLoadTextureLN(_nj_current_texlist, n);
    return result;
}
