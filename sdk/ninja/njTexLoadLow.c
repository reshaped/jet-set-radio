#include <kamui.h>
#include <ninja.h>

#include "ninja/njpvr.h"
#include "ninja/njtexlow_jgr.h"

#define VQ_CODEBOOK 0x800
/* the bytes a small VQ texture with mipmaps copies past the indices its
 * _nj_SVQIndexSizeMM entry counts */
#define VQ_MM_INDEX_EXTRA 10

extern Uint32 _nj_SVQCodeBookSize[7];
extern Uint32 _nj_SVQCodeBookSizeMM[7];
extern Uint32 _nj_SVQIndexSize[7];
extern Uint32 _nj_SVQIndexSizeMM[7];
extern Uint32 _nj_ImageByteSize[11];

Sint32 njGetTextureLevel(Uint32 width, Uint32 height);

/* copy size bytes of a small VQ texture into surface, from the texture's byte
 * offset on. the copy stops at the end of its indices. data holds the bytes
 * from offset. in data, the indices come right after the codebook. in the
 * surface they start VQ_CODEBOOK bytes in, whatever the codebook's size. it
 * returns 0 */
Sint32 njConvertSmallVQToMem(NJS_TEXSURFACE *surface, void *data, Uint32 offset,
                             Uint32 size)
{
    Sint32 level;
    Uint32 booksize;
    Uint32 indexsize;
    Uint32 bookbytes;
    Uint32 indexbytes;
    Uint32 dst;
    Uint8 *src;

    level = njGetTextureLevel(surface->nWidth, surface->nHeight);
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        booksize = _nj_SVQCodeBookSizeMM[level];
        indexsize = _nj_SVQIndexSizeMM[level] + VQ_MM_INDEX_EXTRA;
    } else {
        booksize = _nj_SVQCodeBookSize[level];
        indexsize = _nj_SVQIndexSize[level];
    }

    bookbytes = 0;
    indexbytes = 0;
    if (booksize >= offset) {
        bookbytes = booksize - offset;
        if (size <= bookbytes) {
            bookbytes = size;
        } else {
            indexbytes = size - bookbytes;
            if (indexbytes > indexsize) {
                indexbytes = indexsize;
            }
        }
    } else {
        /* @bug the copy is cut to the indices' whole size, not to what is
         * left of them from offset */
        indexbytes = size;
        if (indexbytes > indexsize) {
            indexbytes = indexsize;
        }
    }

    if (bookbytes) {
        src = data;
        dst = (Uint32)surface->pSurface + offset;
        kmiCopyToFrameBuffer(dst, (KMDWORD *)src, bookbytes);
        if (indexbytes) {
            src += bookbytes;
            /* @bug a copy that starts offset bytes into the codebook puts the
             * indices offset bytes past VQ_CODEBOOK, not at it */
            dst += VQ_CODEBOOK;
            kmiCopyToFrameBuffer(dst, (KMDWORD *)src, indexbytes);
        }
    } else if (indexbytes) {
        src = data;
        dst = (Uint32)surface->pSurface + offset - booksize;
        dst += VQ_CODEBOOK;
        kmiCopyToFrameBuffer(dst, (KMDWORD *)src, indexbytes);
    }
    return 0;
}

Sint32 njConvertSmallVQToMemAll(NJS_TEXSURFACE *surface, void *data)
{
    Sint32 level;
    Uint32 booksize;
    Uint32 indexsize;
    Uint32 dst;
    Uint8 *src;

    level = njGetTextureLevel(surface->nWidth, surface->nHeight);
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        booksize = _nj_SVQCodeBookSizeMM[level];
        indexsize = _nj_SVQIndexSizeMM[level] + VQ_MM_INDEX_EXTRA;
    } else {
        booksize = _nj_SVQCodeBookSize[level];
        indexsize = _nj_SVQIndexSize[level];
    }
    dst = (Uint32)surface->pSurface;
    src = data;
    kmiCopyToFrameBuffer(dst, (KMDWORD *)src, booksize);
    dst += VQ_CODEBOOK;
    src += booksize;
    kmiCopyToFrameBuffer(dst, (KMDWORD *)src, indexsize);
    return 0;
}

Sint32 njLoadTexturePart(NJS_TEXSURFACE *surface, void *data, Uint32 offset,
                         Uint32 size)
{
    Uint32 category;
    Uint32 count;
    Uint32 start;
    Uint32 dst;
    Uint32 bytes;
    Uint32 skip;

    start = offset & ~3;
    count = size & ~3;
    /* a size under 4 loads nothing. a small VQ texture takes offset and size
     * as given. any other takes start and count */
    if (count == 0) {
        return 0;
    } else {
        category =
            (surface->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
        if ((surface->Type & SURFACE_TYPE_BITS) ==
            KM_SURFACETYPE_SMALLVQ_TEXTURE) {
            njConvertSmallVQToMem(surface, data, offset, size);
        } else {
            if (category == KM_TEXTURE_TWIDDLED_MM) {
                skip = NJD_PVR_MM_DUMMYBYTE;
            } else {
                skip = 0;
            }
            dst = start + skip;
            bytes = surface->TextureSize - dst;
            if (dst >= surface->TextureSize) {
                return KMSTATUS_INVALID_ADDRESS;
            }
            if (bytes > count) {
                bytes = count;
            }
            dst += (Uint32)surface->pSurface;
            kmiCopyToFrameBuffer(dst, data, bytes);
        }
    }
    return 0;
}

Sint32 njLoadTextureLow(NJS_TEXSURFACE *surface, void *data)
{
    Uint32 category;
    Sint32 level;

    category =
        (surface->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
    if ((surface->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        njConvertSmallVQToMemAll(surface, data);
    } else {
        if (category == KM_TEXTURE_TWIDDLED_MM) {
            level = njGetTextureLevel(surface->nWidth, surface->nHeight);
            /* @bug the copy starts NJD_PVR_MM_DUMMYBYTE bytes into the
             * surface, but its length is the surface's whole size. so it
             * writes NJD_PVR_MM_DUMMYBYTE bytes past the surface's end, and
             * reads as many past data's _nj_ImageByteSize[level] bytes of
             * mipmaps */
            kmiCopyToFrameBuffer(
                (Uint32)surface->pSurface + NJD_PVR_MM_DUMMYBYTE, data,
                _nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE);
        } else {
            kmiCopyToFrameBuffer((Uint32)surface->pSurface, data,
                                 surface->TextureSize);
        }
    }
    return 0;
}
