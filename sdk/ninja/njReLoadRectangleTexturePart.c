#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njpvr.h"

/* the longest side a rectangle may have, in texels */
#define MAX_SIDE 1024

/* reload a rectangle of tex's surface from texaddr. with
 * NJD_TEXATTR_TYPE_MEMORY in attr, texaddr is the texels. otherwise it names
 * a PVR file, whose PVRT chunk is read into _nj_texture_buffer_st. p[0] to
 * p[6] are kmLoadRectangleTexturePart's width, height, dst_X, dst_Y, src_X,
 * src_Y and src_U. a width or height of 0 or over MAX_SIDE sets
 * NJD_TEXERR_OTHER. it returns 1, or -1 where it fails */
Sint32 njReLoadRectangleTexturePartLN(NJS_TEXMEMLIST *tex, void *texaddr,
                                      Uint32 attr, Uint32 *p)
{
    char path[512];
    NJS_TEXINFO info;
    struct pvrt_header header;
    Uint32 skip;
    Uint32 name;
    Uint32 length;
    char *filename;

    if (p[0] > MAX_SIDE || p[0] == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    if (p[1] > MAX_SIDE || p[1] == 0) {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    if (attr & NJD_TEXATTR_TYPE_MEMORY) {
        void *pixels = texaddr;

        if (kmLoadRectangleTexturePart((PKMSURFACEDESC)&tex->texinfo.texsurface,
                                       pixels, p[0], p[1], p[2], p[3], p[4],
                                       p[5], p[6]) != KMSTATUS_SUCCESS) {
            _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
            return -1;
        }
        while (kmQueryFinishLastTextureDMA()) {
        }
    } else {
        filename = texaddr;
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
        njCheckFileName(path, filename, ".PVR");
#else
        njCheckFileName(path, filename);
#endif
        if (njTexFopen(path) < 0) {
            return -1;
        }
        /* info takes a copy of tex's surface, which nothing reads. the load
         * below writes tex's surface itself */
        info.texsurface = tex->texinfo.texsurface;
        njTexFseek(0, GDD_SEEK_SET);
        do {
            if (njTexFread(&name, CHUNK_WORD_BYTES) < 0) {
                njTexFclose();
                return -1;
            }
            switch (name) {
            case PVRT:
                if (njTexFread(&header, sizeof(header)) < 0) {
                    njTexFclose();
                    return -1;
                }
                break;
            default:
                if (njTexFread(&skip, CHUNK_WORD_BYTES) < 0) {
                    njTexFclose();
                    return -1;
                }
                njTexFseek(skip, GDD_SEEK_CUR);
                break;
            }
        } while (name != PVRT);
        length = header.size - PVRT_HEADER_DATA_SIZE;
        if (length > _nj_texture_buffer_max_size) {
            njTexFclose();
            return -1;
        }
        if (njTexFread(_nj_texture_buffer_st, length) < 0) {
            njTexFclose();
            return -1;
        }
        syCacheOCWB(_nj_texture_buffer_st, length);
        if (kmLoadRectangleTexturePart((PKMSURFACEDESC)&tex->texinfo.texsurface,
                                       (PKMDWORD)_nj_texture_buffer_st, p[0],
                                       p[1], p[2], p[3], p[4], p[5],
                                       p[6]) != KMSTATUS_SUCCESS) {
            _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
            njTexFclose();
            return -1;
        }
        while (kmQueryFinishLastTextureDMA()) {
        }
        njTexFclose();
    }
    return 1;
}

Sint32 njReLoadRectangleTexturePartNum(Uint32 n, void *texaddr, Uint32 attr,
                                       Uint32 *p)
{
    NJS_TEXMEMLIST *tex;
    Sint32 result;

    tex = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    njInitTextureErrStat();
    result = njReLoadRectangleTexturePartLN(tex, texaddr, attr, p);
    if (result < 0) {
        _nj_texerr_.n = n;
    }
    return result;
}

Sint32 njReLoadRectangleTexturePartNumG(Uint32 globalIndex, void *texaddr,
                                        Uint32 attr, Uint32 *p)
{
    Sint32 n, result;

    n = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    njInitTextureErrStat();
    if (n < 0) {
        _nj_texerr_.globalIndex = globalIndex;
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    result =
        njReLoadRectangleTexturePartLN(&_nj_texmemlist[n], texaddr, attr, p);
    if (result < 0) {
        _nj_texerr_.globalIndex = globalIndex;
    }
    return result;
}
