#include <kamui.h>
#include <ninja.h>

#include "ninja/njtexmem.h"

void njReleaseTextureAll(void)
{
    Uint32 i;
    Uint32 j;
    NJS_TEXMEMLIST *tex;
    NJS_TEXMEMLIST *entry;
    Sint32 palettized;
    /* volatile, so each comparison reloads globalIndex from the stack, as the
     * original does */
    volatile Uint32 globalIndex;

    for (i = 0; i < _nj_texmemsize; i++) {
        tex = &_nj_texmemlist[i];
        if (tex->texaddr & TEXMEM_LOADED) {
            palettized = njCheckPaletteType(
                (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
                NJD_TEXFMT_TYPE_MASK);
            kmFreeTexture((PKMSURFACEDESC)&tex->texinfo.texsurface);
            if (palettized != 1) {
                tex->texaddr &= ~TEXMEM_LOADED;
                if (!tex->texaddr) {
                    njFreeTexMemList(tex);
                } else {
                    tex->count = 0;
                }
            } else {
                /* entry is tex under a second name, which adds nothing in C.
                 * this spelling builds the original's code */
                entry = tex;
                globalIndex = entry->globalIndex;
                if (tex->texaddr & TEXMEM_CACHED) {
                    for (j = 0; j < _nj_texmemsize; j++) {
                        if (_nj_texmemlist[j].globalIndex == globalIndex) {
                            _nj_texmemlist[j].count = 0;
                            _nj_texmemlist[j].texaddr &=
                                ~(TEXMEM_LOADED | TEXMEM_SURFACE_OWNER);
                        }
                    }
                } else {
                    for (j = 0; j < _nj_texmemsize; j++) {
                        if (_nj_texmemlist[j].globalIndex == globalIndex) {
                            njFreeTexMemList(&_nj_texmemlist[j]);
                        }
                    }
                }
            }
        }
        if (tex->globalIndex != TEXMEM_FREE) {
            if (!(tex->texaddr & (TEXMEM_CACHED | TEXMEM_LOADED))) {
                njFreeTexMemList(tex);
            }
        }
    }
    _nj_current_texture = -1;
}
