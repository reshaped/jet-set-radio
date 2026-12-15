#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njpvr.h"

#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
#include "ninja/njtexlow_jgr.h"
Sint32 njGetTextureLevel(Uint32 width, Uint32 height);
#define LOAD_PART(surface, data, offset, size)                                 \
    njLoadTexturePart(surface, data, offset, size)
#else
#define LOAD_PART(surface, data, offset, size)                                 \
    kmLoadTexturePart((PKMSURFACEDESC)(surface), (KMDWORD *)(data), offset,    \
                      size)
#endif

/* a 16-bit mip chain stores its levels smallest first. _nj_ImageByteSize[n]
 * is the offset past the level 2^n texels on a side. the chain opens with
 * the 1x1 level's 4 bytes: PADDING_1X1 bytes of padding, then its texel */
extern Uint32 _nj_ImageByteSize[];
#define PADDING_1X1 2
#define TEXEL_SIZE 2

/* read size bytes of the open file through _nj_texture_buffer_st, at most chunk
 * bytes at a time. load each part into work's surface at the offset that at
 * gives. at may use offset, which counts the bytes read before the part. each
 * DMA finishes before the next read reuses the buffer. where a read fails, it
 * closes the file and returns -1 from the function */
#define LOAD_PARTS_OR_RETURN(at)                                               \
    offset = 0;                                                                \
    do {                                                                       \
        if (njTexFread(_nj_texture_buffer_st, chunk) < 0) {                    \
            njTexFclose();                                                     \
            return -1;                                                         \
        }                                                                      \
        syCacheOCWB(_nj_texture_buffer_st, chunk);                             \
        LOAD_PART(&work->texsurface, _nj_texture_buffer_st, (at), chunk);      \
        offset += chunk;                                                       \
        if (size - offset < _nj_texture_buffer_max_size) {                     \
            chunk = size - offset;                                             \
        }                                                                      \
        while (kmQueryFinishLastTextureDMA() != 0) {                           \
        }                                                                      \
    } while (offset != size)

/* load new texels into tex's surface. nothing checks them against its size or
 * format. under NJD_TEXATTR_TYPE_MEMORY, data is the texels, or else the name
 * of a PVR file. a file's VQ, small VQ or palettized texture loads whole,
 * whatever lod is. otherwise, with lod nonzero, a mipmapped surface loads only
 * its level of lod texels on a side. from a file, that lod must be a power of
 * two up to 1024.
 *
 * it returns -1 where a load from memory fails, or where the file fails to
 * open or read. from a file, it also returns -1 where lod is no such power.
 * otherwise it returns 1, even where the load of one of a file's parts fails.
 *
 * this describes the build with NJ_TEXTURE_EXPLICIT_EXTENSION, which
 * njReLoadTextureNum_jgr.c defines. without it, a file's level comes from the
 * surface's width, not from lod */
/* @bug the original returns -1 for a lod that is no power of two, and leaves
 * the file open. it also loads a file's level over the next larger one */
Sint32 njReLoadTextureLN(NJS_TEXMEMLIST *tex, void *data, Uint32 attr,
                         Uint32 lod)
{
    char path[512];
    NJS_TEXINFO info;
    NJS_TEXINFO *work;
    struct pvrt_header header;
    Uint32 skip;
    Sint32 level;
    Uint32 name;
    Uint32 size;
    Uint32 offset;
    Uint32 chunk;
    Uint32 category;
    char *filename;

    category = (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
               NJD_TEXFMT_TYPE_MASK;
    if (attr & NJD_TEXATTR_TYPE_MEMORY) {
#ifndef NJ_TEXTURE_EXPLICIT_EXTENSION
        void *pixels = data;
#endif
        if ((tex->texinfo.texsurface.fSurfaceFlags &
             KM_SURFACEFLAGS_MIPMAPED) &&
            lod) {
            if (kmReLoadMipmap((PKMSURFACEDESC)&tex->texinfo.texsurface,
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
                               data, lod)) {
#else
                               pixels, lod)) {
#endif
                _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
                return -1;
            }
            while (kmQueryFinishLastTextureDMA() != 0) {
            }
        } else {
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
            if (njLoadTextureLow(&tex->texinfo.texsurface, data)) {
                _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
                return -1;
            }
#else
            if (njTexDownloadMipMap(pixels, &tex->texinfo) < 0) {
                return -1;
            }
#endif
        }
    } else {
        filename = data;
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
        njCheckFileName(path, filename, ".PVR");
#else
        njCheckFileName(path, filename);
#endif
        if (njTexFopen(path) < 0) {
            return -1;
        }
        work = &info;
        work->texsurface = tex->texinfo.texsurface;
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
        size = work->texsurface.TextureSize;
#endif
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
                /* @bug after a failed read of the chunk's size, only the port
                 * returns. the original seeks by skip, which the read may
                 * leave unset, and reads on from the closed file */
                if (njTexFread(&skip, CHUNK_WORD_BYTES) < 0) {
                    njTexFclose();
#ifdef NONMATCHING
                    return -1;
#endif
                }
                njTexFseek(skip, GDD_SEEK_CUR);
                break;
            }
        } while (name != PVRT);

        switch (category) {
        case KM_TEXTURE_SMALLVQ:
        case KM_TEXTURE_SMALLVQ_MM:
#ifndef NJ_TEXTURE_EXPLICIT_EXTENSION
            size = work->texsurface.TextureSize;
            if (njTexFread(_nj_texture_buffer_st, size) < 0) {
                njTexFclose();
                return -1;
            }
            syCacheOCWB(_nj_texture_buffer_st, size);
            if (kmLoadTexture((PKMSURFACEDESC)&work->texsurface,
                              (KMDWORD *)_nj_texture_buffer_st, 0, 0)) {
                _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
                njTexFclose();
                return -1;
            }
            while (kmQueryFinishLastTextureDMA() != 0) {
            }
            break;
#endif
        case KM_TEXTURE_VQ:
        case KM_TEXTURE_VQ_MM:
        case KM_TEXTURE_PALETTIZE4:
        case KM_TEXTURE_PALETTIZE4_MM:
        case KM_TEXTURE_PALETTIZE8:
        case KM_TEXTURE_PALETTIZE8_MM:
            size = work->texsurface.TextureSize;
            if (size <= _nj_texture_buffer_max_size) {
                chunk = size;
            } else {
                chunk = _nj_texture_buffer_max_size;
            }
            LOAD_PARTS_OR_RETURN(offset);
            break;
        default:
            if ((work->texsurface.fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) &&
                lod) {
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
#ifdef NONMATCHING
                /* a 1x1 level loads its 2 bytes of padding with its texel, as
                 * njLoadTexturePart loads only whole words */
                Uint32 start;

                level = njGetTextureLevel(lod, lod);
                if (level < 0) {
                    njTexFclose();
                    return -1;
                }
                start = level ? _nj_ImageByteSize[level - 1] : 0;
                njTexFseek(start, GDD_SEEK_CUR);
                size = _nj_ImageByteSize[level] - start;
#else
                /* @bug LOAD_PARTS_OR_RETURN below loads the level at
                 * _nj_ImageByteSize[level], its end, where the next larger
                 * level starts. for lod 1, level is unset there. the 1x1
                 * level's texel loads nothing anyway, since njLoadTexturePart
                 * loads only whole words */
                if (lod == 1) {
                    njTexFseek(PADDING_1X1, GDD_SEEK_CUR);
                } else {
                    level = njGetTextureLevel(lod, lod);
                    /* @bug for a lod other than a power of two from 2 to 1024,
                     * it returns -1 and leaves the file open */
                    if (level < 0) {
                        return -1;
                    }
                    njTexFseek(_nj_ImageByteSize[level - 1], GDD_SEEK_CUR);
                }
                size = lod * lod * TEXEL_SIZE;
#endif
#else
                switch (work->texsurface.nWidth) {
                case 1:
                    level = 11;
                    break;
                case 2:
                    level = 10;
                    break;
                case 4:
                    level = 9;
                    break;
                case 8:
                    level = 8;
                    break;
                case 16:
                    level = 7;
                    break;
                case 32:
                    level = 6;
                    break;
                case 64:
                    level = 5;
                    break;
                case 128:
                    level = 4;
                    break;
                case 256:
                    level = 3;
                    break;
                case 512:
                    level = 2;
                    break;
                case 1024:
                    level = 1;
                    break;
                default:
                    return -1;
                }
                njTexFseek(_nj_ImageByteSize[level], GDD_SEEK_CUR);
                size = work->texsurface.nWidth * work->texsurface.nWidth *
                       TEXEL_SIZE;
#endif
                if (size < _nj_texture_buffer_max_size) {
                    chunk = size;
                } else {
                    chunk = _nj_texture_buffer_max_size;
                }
#if defined(NJ_TEXTURE_EXPLICIT_EXTENSION) && defined(NONMATCHING)
                LOAD_PARTS_OR_RETURN(start + offset);
#else
                LOAD_PARTS_OR_RETURN(_nj_ImageByteSize[level] + offset);
#endif
            } else {
                size = work->texsurface.TextureSize;
                if (size < _nj_texture_buffer_max_size) {
                    chunk = size;
                } else {
                    chunk = _nj_texture_buffer_max_size;
                }
                LOAD_PARTS_OR_RETURN(offset);
            }
        }
        njTexFclose();
    }
    return 1;
}

Sint32 njReLoadTextureNum(Uint32 n, void *data, Uint32 attr, Uint32 lod)
{
    NJS_TEXMEMLIST *tex;
    Sint32 result;

    tex = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    njInitTextureErrStat();
    result = njReLoadTextureLN(tex, data, attr, lod);
    if (result < 0) {
        _nj_texerr_.n = n;
    }
    return result;
}
