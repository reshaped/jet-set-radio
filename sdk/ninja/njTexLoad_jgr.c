#pragma aligndata32(_nj_file_buffer)

#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njpvr.h"
#include "ninja/njtexload_jgr.h"
#include "ninja/njtexlow_jgr.h"

Sint32 njLoadTexMemFromFile(NJS_TEXNAME *texname, NJS_TEXINFO *info)
{
    Sint32 stat;
    Sint32 size;
    Sint32 texsize;
    Uint32 part;
    Uint32 offset;
    /* nothing uses header, here or in the two cache loads below. it stays
     * because each of their stack frames in the original holds its 16 bytes */
    struct pvrt_chunk header;

    if ((stat = njGetSurfacePvr(info, texname->attr, &size)) < 0) {
        return stat;
    }
    texsize = info->texsurface.TextureSize;
    size -= sizeof(NJS_PVRHEADERDATA);
    if (size > texsize) {
        size = size - texsize;
    } else {
        texsize = size;
        size = 0;
    }
    if ((Uint32)texsize <= _nj_texture_buffer_max_size) {
        part = texsize;
    } else {
        part = _nj_texture_buffer_max_size;
    }
    offset = 0;
    if (texsize > 0) {
        do {
            if (njTexFread(_nj_texture_buffer_st, part) < 0) {
                kmFreeTexture((PKMSURFACEDESC)&info->texsurface);
                return -1;
            }
            syCacheOCWB(_nj_texture_buffer_st, part);
            njLoadTexturePart(&info->texsurface, _nj_texture_buffer_st, offset,
                              part);
            offset += part;
            if (texsize - offset < _nj_texture_buffer_max_size) {
                part = texsize - offset;
            }
            while (kmQueryFinishLastTextureDMA() != 0) {
            }
        } while (offset != (Uint32)texsize);
    }
    if (size > 0) {
        njTexFseek(size, GDD_SEEK_CUR);
    }
    return 1;
}

Sint32 njLoadCacheFromFile(NJS_TEXNAME *texname, NJS_TEXINFO *info)
{
    Sint32 stat;
    Sint32 size;
    Sint32 texsize;
    void *cache;
    struct pvrt_chunk header;

    if ((stat = njGetInfoPvr(info, texname->attr, &size)) < 0) {
        return stat;
    }
    texsize = info->texsurface.TextureSize;
    size -= sizeof(NJS_PVRHEADERDATA);
    if (size > texsize) {
        size = size - texsize;
    } else {
        texsize = size;
        size = 0;
    }
    cache = njCacheTextureMalloc(texsize);
    if (cache == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_MAINMEMORY;
        return -NJD_TEXERR_MAINMEMORY;
    }
    if (njTexFread(cache, texsize) < 0) {
        return -NJD_TEXERR_FILELOAD;
    }
    syCacheOCWB(cache, texsize);
    if (size > 0) {
        njTexFseek(size, GDD_SEEK_CUR);
    }
    info->texaddr = cache;
    return 1;
}

Sint32 njLoadCacheFromMemory(NJS_TEXNAME *texname, NJS_TEXINFO *info)
{
    Sint32 stat;
    Sint32 texsize;
    void *cache;
    struct pvrt_chunk header;

    if ((stat = njGetInfoMemory(info)) < 0) {
        return stat;
    }
    texsize = info->texsurface.TextureSize;
    cache = njCacheTextureMalloc(texsize);
    if (cache == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_MAINMEMORY;
        return -NJD_TEXERR_MAINMEMORY;
    }
    njMemCopy(cache, info->texaddr, texsize);
    syCacheOCWB(cache, texsize);
    info->texaddr = cache;
    return 1;
}

Sint32 njLoadTexMemFromMemory(NJS_TEXNAME *texname, NJS_TEXINFO *info)
{
    Sint32 stat;

    if ((stat = njGetInfoMemory(info)) < 0) {
        return stat;
    }
    if (njLoadTextureLow(&info->texsurface, info->texaddr) != 0) {
        kmFreeTexture((PKMSURFACEDESC)&info->texsurface);
        _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
        return -NJD_TEXERR_TEXMEMLOAD;
    }
    while (kmQueryFinishLastTextureDMA() != 0) {
    }
    return 1;
}

Sint32 njGetInfoMemory(NJS_TEXINFO *info)
{
    Sint32 width;
    Sint32 height;

    width = info->texsurface.nWidth;
    height = info->texsurface.nHeight;
    if (njCreateTextureSurface(&info->texsurface, width, height,
                               info->texsurface.Type >>
                                   TEXSURFACE_FORMAT_SHIFT) != 0) {
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        return -NJD_TEXERR_SURFACE;
    }
    return 1;
}

/* njTexFile's sector buffer. aligned to 32 bytes, it lets gdFsRead use the
 * file's transfer mode instead of the CPU */
#pragma section 32
Sint8 _nj_file_buffer[GDD_FS_SCTSIZE];
