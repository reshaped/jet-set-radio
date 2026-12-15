/* Ninja's texture record list and its searches */
#include <ninja.h>
#include <sg_xpt.h>

#include "ninja/njtexmem.h"

Sint32 njSearchTexList2(NJS_TEXMEMLIST *list, Uint32 n, NJS_TEXMEMLIST *tex);

/* the index of the record njEntryTexMemList and njTexMemList try first for a
 * free one. when it is taken, both scan from the list's start */
static Uint32 texmem_next_free = 0;

void njInitTexMemList(NJS_TEXMEMLIST *addr, Uint32 n)
{
    Uint32 i;

    _nj_texmemlist = addr;
    _nj_texmemsize = n;
    for (i = 0; i < _nj_texmemsize; i++) {
        _nj_texmemlist[i].globalIndex = TEXMEM_FREE;
        _nj_texmemlist[i].bank = TEXMEM_FREE;
#ifdef NJ_TEXLIST_111
        _nj_texmemlist[i].texaddr = 0;
#endif
        _nj_texmemlist[i].count = 0;
    }
    texmem_next_free = 0;
    _nj_tex_count = 0;
}

void njEntryTexMemList(Uint32 *handle, NJS_TEXINFO *info, Uint32 globalIndex,
                       Uint32 texaddr, Uint32 bank)
{
    Uint32 i;

    if (_nj_texmemlist[texmem_next_free].globalIndex == TEXMEM_FREE) {
        i = texmem_next_free;
    } else {
        for (i = 0; i < _nj_texmemsize; i++) {
            if (_nj_texmemlist[i].globalIndex == TEXMEM_FREE) {
                break;
            }
        }
    }
    if (i != _nj_texmemsize - 1) {
        texmem_next_free = i + 1;
    } else {
        texmem_next_free = 0;
    }
    *handle = (Uint32)&_nj_texmemlist[i];
    _nj_texmemlist[i].texinfo.texsurface.Type = info->texsurface.Type;
    _nj_texmemlist[i].texinfo.texsurface.BitDepth = info->texsurface.BitDepth;
    _nj_texmemlist[i].texinfo.texsurface.PixelFormat =
        info->texsurface.PixelFormat;
    _nj_texmemlist[i].texinfo.texsurface.nWidth = info->texsurface.nWidth;
    _nj_texmemlist[i].texinfo.texsurface.nHeight = info->texsurface.nHeight;
    _nj_texmemlist[i].texinfo.texsurface.TextureSize =
        info->texsurface.TextureSize;
    _nj_texmemlist[i].texinfo.texsurface.fSurfaceFlags =
        info->texsurface.fSurfaceFlags;
    _nj_texmemlist[i].texinfo.texsurface.pSurface = info->texsurface.pSurface;
    _nj_texmemlist[i].texinfo.texaddr = info->texaddr;
    _nj_texmemlist[i].globalIndex = globalIndex;
    _nj_texmemlist[i].bank = bank;
    _nj_texmemlist[i].texaddr = texaddr;
#ifdef NJ_TEXLIST_111
    _nj_texmemlist[i].texaddr &= ~TEXMEM_SURFACE_OWNER;
#endif
    if (texaddr & (TEXMEM_LOADED | TEXMEM_UNK_4)) {
        _nj_texmemlist[i].count = 1;
#ifdef NJ_TEXLIST_111
        njSetTextureParam(&_nj_texmemlist[i]);
#endif
    } else {
        _nj_texmemlist[i].count = 0;
    }
    if ((Uint32)_nj_tex_count <= i) {
        _nj_tex_count++;
    }
}

void njFreeTexMemList(NJS_TEXMEMLIST *tex)
{
    Uint32 i;
#ifndef NJ_TEXLIST_111
    Uint32 last;
#endif

    tex->globalIndex = TEXMEM_FREE;
    tex->bank = TEXMEM_FREE;
#ifdef NJ_TEXLIST_111
    tex->tspparambuffer = 0;
    tex->texparambuffer = 0;
#endif
    tex->texinfo.texaddr = NULL;
    tex->texinfo.texsurface.Type = 0;
    tex->texinfo.texsurface.BitDepth = 0;
    tex->texinfo.texsurface.PixelFormat = 0;
    tex->texinfo.texsurface.nWidth = 0;
    tex->texinfo.texsurface.nHeight = 0;
    tex->texinfo.texsurface.TextureSize = 0;
    tex->texinfo.texsurface.fSurfaceFlags = 0;
    tex->texinfo.texsurface.pSurface = NULL;
    tex->texaddr = 0;
    tex->count = 0;
    i = ((Uint32)tex - (Uint32)_nj_texmemlist) / sizeof(NJS_TEXMEMLIST);
    if (_nj_tex_count > 0 && i == (Uint32)(_nj_tex_count - 1)) {
        while (_nj_tex_count > 0 &&
               _nj_texmemlist[_nj_tex_count - 1].globalIndex == TEXMEM_FREE) {
            _nj_tex_count--;
        }
    }
#ifdef NJ_TEXLIST_111
    for (i = 0; i < _nj_texmemsize; i++) {
        if (_nj_texmemlist[i].globalIndex == TEXMEM_FREE) {
            break;
        }
    }
    texmem_next_free = i;
#else
    last = _nj_tex_count - 1;
    if (texmem_next_free > last) {
        texmem_next_free = last;
    } else {
        texmem_next_free = 0;
    }
#endif
}

Sint32 njSearchTexList(NJS_TEXMEMLIST *list, Uint32 n, Uint32 globalIndex)
{
    Uint32 i;

    if (list == NULL) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        if (list[i].globalIndex == globalIndex) {
            return i;
        }
    }
    return -1;
}

/* the index in list of the record tex points to. it is -1 where list or tex
 * is null. it is -1 too where tex isn't the address of one of the n
 * records */
Sint32 njSearchTexList2(NJS_TEXMEMLIST *list, Uint32 n, NJS_TEXMEMLIST *tex)
{
    Uint32 offset;
    Uint32 i;
    Uint32 rest;
    Uint32 size;

    if (tex == NULL) {
        return -1;
    }
    if (list == NULL) {
        return -1;
    }
    size = sizeof(NJS_TEXMEMLIST);
    offset = (Uint32)tex - (Uint32)list;
    rest = offset % size;
    if (rest != 0) {
        return -1;
    }
    i = offset / size;
    if (i >= n) {
        return -1;
    }
    return i;
}

Sint32 njSearchTexList3(NJS_TEXMEMLIST *list, Uint32 n, Uint32 globalIndex,
                        Uint32 bank)
{
    Uint32 i;

    if (list == NULL) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        if (list[i].globalIndex == globalIndex) {
            if (list[i].bank == bank) {
                return i;
            }
        }
    }
    return -1;
}

void njSetFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr)
{
    Uint32 i;
    NJS_TEXMEMLIST *tex;

    for (i = 0; i < _nj_texmemsize; i++) {
        tex = &_nj_texmemlist[i];
        if (tex->globalIndex == globalIndex) {
            tex->texaddr |= flag;
            tex->texinfo.texaddr = addr;
            if (flag & TEXMEM_LOADED) {
#ifdef NJ_TEXLIST_111
                tex->count++;
                njSetTextureParam(tex);
#else
                tex->count = 1;
                njSetTextureParam(tex);
                njSetPaletteBankLN(tex, tex->bank);
#endif
            }
        }
    }
}

#ifdef NJ_TEXLIST_111
/* clear flag in the texaddr of each record with globalIndex. a record left
 * without TEXMEM_LOADED loses its surface and its users. one left without
 * TEXMEM_CACHED loses its texels' address. one left with neither is freed. addr
 * goes unread */
void njClearFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr)
{
    Uint32 i;
    NJS_TEXMEMLIST *tex;

    for (i = 0; i < _nj_texmemsize; i++) {
        tex = &_nj_texmemlist[i];
        if (tex->globalIndex == globalIndex) {
            tex->texaddr &= ~flag;
            if (!(tex->texaddr & TEXMEM_LOADED)) {
                tex->texinfo.texsurface.pSurface = NULL;
                tex->count = 0;
            }
            if (!(tex->texaddr & TEXMEM_CACHED)) {
                tex->texinfo.texaddr = NULL;
            }
            if (!(tex->texaddr & (TEXMEM_LOADED | TEXMEM_CACHED))) {
                njFreeTexMemList(tex);
            }
        }
    }
}

void njAddTextureCount(Uint32 globalIndex)
{
    Uint32 i;
    NJS_TEXMEMLIST *tex = _nj_texmemlist;

    for (i = 0; i < _nj_texmemsize; tex++, i++) {
        if (tex->globalIndex == globalIndex) {
            tex->count++;
        }
    }
}
#endif

NJS_TEXINFO *njTexMemList(Uint32 globalIndex)
{
    Uint32 i;
    Uint32 next;
    NJS_TEXMEMLIST *list;

    next = texmem_next_free;
    list = _nj_texmemlist;
    if (list[next].globalIndex == TEXMEM_FREE) {
        i = next;
    } else {
        for (i = 0; i < _nj_texmemsize; i++) {
            if (list[i].globalIndex == TEXMEM_FREE) {
                break;
            }
        }
    }
    return &list[i].texinfo;
}
