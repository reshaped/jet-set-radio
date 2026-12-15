#include <ninja.h>

#include "ninja/njtexmem.h"

void njClearFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr);

void njReleaseCacheTextureAll(void)
{
    Uint32 i;
    NJS_TEXMEMLIST *tex;
    Sint32 palettized;
    Uint32 globalIndex;

    for (i = 0; i < _nj_texmemsize; i++) {
        tex = &_nj_texmemlist[i];
        if (tex->texaddr & TEXMEM_CACHED) {
            palettized = njCheckPaletteType(
                (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
                NJD_TEXFMT_TYPE_MASK);
            njCacheTextureFree(tex->texinfo.texaddr);
            if (palettized != 1) {
                tex->texaddr &= ~TEXMEM_CACHED;
                if (tex->texaddr == 0) {
                    njFreeTexMemList(tex);
                }
            } else {
                globalIndex = tex->globalIndex;
                njClearFlagAddrAllTexture(globalIndex, TEXMEM_CACHED, 0);
            }
        }
        if (tex->globalIndex != TEXMEM_FREE) {
            if (!(tex->texaddr & (TEXMEM_CACHED | TEXMEM_LOADED))) {
                njFreeTexMemList(tex);
            }
        }
    }
}
