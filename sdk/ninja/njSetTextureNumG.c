#include <kamui.h>
#include <ninja.h>

#include "ninja/njkamui.h"

/* njSetTextureNum by global index: make the texture whose _nj_texmemlist
 * record holds globalIndex current. it returns -1, and changes nothing, when
 * no record holds globalIndex, and 1 otherwise */
Sint32 njSetTextureNumG(Uint32 globalIndex)
{
    Sint32 change = 0;
    Sint32 index;
    NJS_TEXMEMLIST *tex;
    Uint32 tsp, texture;

    if (globalIndex != _nj_current_texture) {
        change = 1;
        index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        if (index < 0) {
            return -1;
        }
        tex = &_nj_texmemlist[index];
    } else {
        index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        if (index < 0) {
            return -1;
        }
        tex = &_nj_texmemlist[index];
        if (_nj_current_texture_bank != tex->bank) {
            change = 1;
        }
    }
    if (change) {
        _nj_current_texture = globalIndex;
        _nj_current_texture_bank = tex->bank;
        tsp = _nj_current_ctx_->TSPPARAMBUFFER;
        tsp &= ~TSP_UV_SIZE;
        tsp |= tex->tspparambuffer & TSP_UV_SIZE;
        _nj_current_ctx_->TSPPARAMBUFFER = tsp;
        texture = tex->texparambuffer;
        _nj_texglobal_color_ =
            tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
        _nj_current_ctx_->TexturePARAMBUFFER = texture;
        kmSetVertexRenderState(_nj_current_ctx_);
    }
    return 1;
}
