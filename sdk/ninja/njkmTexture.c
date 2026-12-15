/* more setters for _nj_parameterkm_'s header words. they select a texture by
 * global index and by texture record, and set a material's TSP fields.
 * njZBufferkmMode and njMipmapkmAdjust keep the rule njkmModes.c gives its
 * setters */
#include "ninja/njkamui.h"

#define MATERIAL_TSP                                                           \
    (TSP_FACTORS | TSP_FLIP | TSP_CLAMP | TSP_FILTER | TSP_SUPERSAMPLE |       \
     TSP_MIPMAP_D)

/* select the texture with globalIndex, as njSetkmTextureNum selects a list's
 * entry. globalIndex must be in _nj_texmemlist. njSearchTexList's -1 for a
 * missing one is used unchecked as an index. on the SH-4 that index is the
 * record before the first */
Sint32 njSetkmTextureNumG(Uint32 globalIndex)
{
    Bool changed = FALSE;
    register Uint32 i;
    register NJS_TEXMEMLIST *tex;

    if (globalIndex != _nj_current_texture) {
        changed = TRUE;
        /* this search's result is dropped: the search below runs again */
        (void)njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    } else {
        i = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        /* the two lines below leave i as it was */
        ++i;
        --i;
        tex = &_nj_texmemlist[i];
        if (_nj_current_texture_bank != tex->bank) {
            changed = TRUE;
        }
    }
    if (changed) {
        i = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        tex = &_nj_texmemlist[i];
        _nj_current_texture = globalIndex;
        _nj_current_texture_bank = tex->bank;
        /* globalIndex serves as a scratch word from here on */
        globalIndex = _nj_parameterkm_.TSPPARAMBUFFER;
        globalIndex &= ~TSP_UV_SIZE;
        globalIndex |= tex->tspparambuffer & TSP_UV_SIZE;
        _nj_parameterkm_.TSPPARAMBUFFER = globalIndex;
        globalIndex = tex->texparambuffer;
        _nj_parameterkm_.TexturePARAMBUFFER = globalIndex;
        _nj_texglobal_color_ =
            tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    }
    return _nj_texglobal_color_;
}

/* select record n of _nj_texmemlist as njSetkmTextureNum selects a list's
 * entry, but even when its texture is current */
Sint32 njSetkmTextureMemList(Uint32 n)
{
    register Uint32 word;

    _nj_current_texture = _nj_texmemlist[n].globalIndex;
    _nj_current_texture_bank = _nj_texmemlist[n].bank;
    word = _nj_parameterkm_.TSPPARAMBUFFER;
    word &= ~TSP_UV_SIZE;
    word |= _nj_texmemlist[n].tspparambuffer & TSP_UV_SIZE;
    _nj_parameterkm_.TSPPARAMBUFFER = word;
    word = _nj_texmemlist[n].texparambuffer;
    _nj_parameterkm_.TexturePARAMBUFFER = word;
    _nj_texglobal_color_ =
        _nj_texmemlist[n].texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    return _nj_texglobal_color_;
}

void njSetkmModelAttr(Uint32 attr)
{
    Uint32 tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~MATERIAL_TSP;

    tsp |= attr & MATERIAL_TSP;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
}

/* TRUE lets polygons write their depth, and FALSE stops them */
void njZBufferkmMode(Int mode)
{
    switch (mode) {
    case TRUE:
        _nj_parameterkm_.ISPPARAMBUFFER &= ~ISP_Z_WRITE_DISABLE;
        break;
    case FALSE:
        _nj_parameterkm_.ISPPARAMBUFFER |= ISP_Z_WRITE_DISABLE;
        break;
    }
}

void njMipmapkmAdjust(Uint32 mode)
{
    _nj_parameterkm_.TSPPARAMBUFFER =
        (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_MIPMAP_D) | mode;
}
