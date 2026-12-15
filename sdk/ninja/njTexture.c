/* texture setup and teardown, texture list loading and selection, texture
 * memory queries, and the texture error status */
#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "ninja/njtexmem.h"

/* the top 16 global indexes, from USER_INDEX_LIMIT up, are reserved.
 * USER_INDEX_MAX is the highest index below them, and _nj_user_globalIndex's
 * first value */
#define USER_INDEX_LIMIT 0xfffffff0
#define USER_INDEX_MAX 0xffffffef
/* _nj_texerr_'s n and globalIndex while it names no texture */
#define TEXERR_NONE 0xffffffff

/* two variables of njGlobal.c that no header declares. njInitTexture gives
 * them their initial values again, and nothing reads them */
extern Int _nj_loadtexreq_mode_;
extern Int _nj_loadtexreq_i_;
/* the current texture's NJD_TEXFMT_ type and pixel format, the top half of
 * its surface's Type */
extern Uint32 _nj_texglobal_color_;

void njInitTextureGlobalIndex(Uint32 globalIndex)
{
    if (globalIndex >= USER_INDEX_LIMIT) {
        _nj_user_globalIndex = USER_INDEX_MAX;
    } else {
        _nj_user_globalIndex = globalIndex;
    }
}

void njInitTextureBuffer(Sint8 *addr, Uint32 size)
{
    _nj_texture_buffer_st = addr;
    _nj_texture_buffer_max_size = (size >> SECTOR_SHIFT) << SECTOR_SHIFT;
}

void njInitTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    njInitTexMemList(addr, n);
    _nj_current_texture_path[0] = '\0';
    _nj_loadtexreq_mode_ = 2;
    _nj_loadtexreq_i_ = 0;
    _nj_tex_err_surface.Type = 0;
    _nj_tex_err_surface.BitDepth = 0;
    _nj_tex_err_surface.PixelFormat = 0;
    _nj_tex_err_surface.nWidth = 0;
    _nj_tex_err_surface.nHeight = 0;
    _nj_tex_err_surface.TextureSize = 0;
    _nj_tex_err_surface.fSurfaceFlags = 0;
    _nj_tex_err_surface.pSurface = NULL;
}

void njExitTexture(void)
{
    njReleaseTextureAll();
    njReleaseCacheTextureAll();
    _nj_tex_err_surface.Type = 0;
    _nj_tex_err_surface.BitDepth = 0;
    _nj_tex_err_surface.PixelFormat = 0;
    _nj_tex_err_surface.nWidth = 0;
    _nj_tex_err_surface.nHeight = 0;
    _nj_tex_err_surface.TextureSize = 0;
    _nj_tex_err_surface.fSurfaceFlags = 0;
    _nj_tex_err_surface.pSurface = NULL;
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;

    njInitTextureErrStat();
    if (texlist->nbTexture <= 0) {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    for (i = 0; i < texlist->nbTexture; i++) {
        if (njLoadTextureLN(texlist, i) < 0) {
            _nj_texerr_.n = i;
            return -1;
        }
    }
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    if (texlist == NULL) {
        return -1;
    }
    _nj_current_texlist = texlist;
    return 1;
}

/* _nj_texglobal_color_ takes the top half of a newly selected record's Type */
Sint32 njSetTextureNum(Uint32 n)
{
    NJS_TEXMEMLIST *texmemlist;
    register Uint32 tsp;
    Uint32 texture;

    texmemlist = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    if (texmemlist->globalIndex != _nj_current_texture ||
        _nj_current_texture_bank != texmemlist->bank) {
        _nj_current_texture = texmemlist->globalIndex;
        _nj_current_texture_bank = texmemlist->bank;
        tsp = _nj_current_ctx_->TSPPARAMBUFFER & ~TSP_UV_SIZE;
        _nj_current_ctx_->TSPPARAMBUFFER =
            tsp | (texmemlist->tspparambuffer & TSP_UV_SIZE);
        texture = texmemlist->texparambuffer;
        _nj_texglobal_color_ =
            texmemlist->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
        _nj_current_ctx_->TexturePARAMBUFFER = texture;
        kmSetVertexRenderState(_nj_current_ctx_);
    }
    return 1;
}

Uint32 njCalcTexture(Uint32 flag)
{
    KMUINT32 size;
    KMUINT32 block;

    if (flag == NJD_TEXMEM_MAXSIZE) {
        return _nj_tex_max_free_size;
    } else {
        kmGetFreeTextureMem(&size, &block);
        if (flag == NJD_TEXMEM_FREESIZE) {
            return size;
        }
        return block;
    }
}

void njSetTexturePath(const char *path)
{
    _builtin_strcpy(_nj_current_texture_path, path);
}

/* a texture that Kamui moves has only the surface it was allocated for
 * updated, a TEXMEM_SURFACE_OWNER record's */
void njGarbageTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    Uint32 i, j;
    Uint32 globalIndex;
    void *surface;

    kmGarbageCollectTexture();
    /* @bug a record before its texture's TEXMEM_SURFACE_OWNER record in addr
     * gets its words from the pSurface it held before. the copy comes later,
     * so where the texture moved, that record's texture word keeps the old
     * address */
    for (i = 0; i < n; i++) {
        globalIndex = addr[i].globalIndex;
        if (globalIndex != TEXMEM_FREE && (addr[i].texaddr & TEXMEM_LOADED)) {
            if (addr[i].texaddr & TEXMEM_SURFACE_OWNER) {
                surface = addr[i].texinfo.texsurface.pSurface;
                for (j = 0; j < n; j++) {
                    if (globalIndex == addr[j].globalIndex) {
                        addr[j].texinfo.texsurface.pSurface = surface;
                    }
                }
            }
            njSetTextureParam(&addr[i]);
        }
    }
}

NJS_TEXERRSTAT *njGetTextureErrStat(void)
{
    return &_nj_texerr_;
}

void njInitTextureErrStat(void)
{
    _nj_texerr_.n = TEXERR_NONE;
    _nj_texerr_.globalIndex = TEXERR_NONE;
    _nj_texerr_.texerr = 0;
    _nj_texerr_.gdstat = 0;
    _nj_texerr_.gderr = 0;
}
