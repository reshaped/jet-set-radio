#include <kamui.h>
#include <ninja.h>

Sint32 njReLoadTextureLN(NJS_TEXMEMLIST *tex, void *data, Uint32 attr,
                         Uint32 lod);

Sint32 njReLoadTextureNumG(Uint32 globalIndex, void *data, Uint32 attr,
                           Uint32 lod)
{
    Sint32 index;
    Sint32 result;

    index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    if (index < 0) {
        _nj_texerr_.globalIndex = globalIndex;
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    njInitTextureErrStat();
    result = njReLoadTextureLN(&_nj_texmemlist[index], data, attr, lod);
    if (result < 0) {
        _nj_texerr_.globalIndex = globalIndex;
    }
    return result;
}
