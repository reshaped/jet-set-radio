#include <kamui.h>
#include <ninja.h>

Sint32 njReadTextureLN(NJS_TEXMEMLIST *tex, void *dest)
{
    NJS_TEXINFO info;
    KMSTATUS status;

    info.texsurface = tex->texinfo.texsurface;
    status = kmGetTexture((PKMDWORD)dest, (PKMSURFACEDESC)&info.texsurface);
    if (status != KMSTATUS_SUCCESS) {
        return -1;
    }
    return 1;
}

Sint32 njReadTextureNum(Uint32 n, void *dest)
{
    NJS_TEXMEMLIST *tex;
    Sint32 status;

    tex = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    njInitTextureErrStat();
    status = njReadTextureLN(tex, dest);
    if (status < 0) {
        _nj_texerr_.n = n;
    }
    return status;
}

Sint32 njReadTextureNumG(Uint32 globalIndex, void *dest)
{
    Sint32 index;
    Sint32 status;

    index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    njInitTextureErrStat();
    if (index < 0) {
        _nj_texerr_.globalIndex = globalIndex;
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    status = njReadTextureLN(&_nj_texmemlist[index], dest);
    if (status < 0) {
        _nj_texerr_.globalIndex = globalIndex;
    }
    return status;
}
