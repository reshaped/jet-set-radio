#include <kamui.h>
#include <ninja.h>

#include "ninja/njpvr.h"

/* a VQ texture's codebook in bytes: 256 entries of four 16-bit texels */
#define VQ_CODEBOOK 0x800
#define VQ_MIP_PADDING 10
/* a second twiddled, mipmapped type, which kamui.h has no name for */
#define KM_TEXTURE_TWIDDLED_MM_ALT 0x1200

/* sizes in bytes, by njGetTextureLevel's level. _nj_ImageByteSize is a mipmap
 * chain's at 16 bits a texel. the SVQ tables are a small VQ texture's, and end
 * at level 6, a side of 64 texels */
extern Uint32 _nj_ImageByteSize[11];
extern Uint32 _nj_SVQCodeBookSize[7];
extern Uint32 _nj_SVQCodeBookSizeMM[7];
extern Uint32 _nj_SVQIndexSize[7];
extern Uint32 _nj_SVQIndexSizeMM[7];

Uint32 njTextureSizeAddDummy(NJS_TEXSURFACE *surface);
Uint32 njTextureSize_Normal(NJS_TEXSURFACE *surface);
Uint32 njTextureSize_VQ(NJS_TEXSURFACE *surface);
Uint32 njTextureSize_Palettized(NJS_TEXSURFACE *surface);
Uint32 njTextureSize_SVQ(NJS_TEXSURFACE *surface);

/* describe a width by height texture of an NJD_TEXFMT_ type in surface. that
 * sets its Kamui type, pixel format, flags and TextureSize. it returns
 * KMSTATUS_SUCCESS, or KMSTATUS_INVALID_TEXTURE_TYPE for a texture it
 * refuses, and fills surface either way.
 *
 * a type that is not palettized needs a color format from
 * KM_TEXTURE_ARGB1555 to KM_TEXTURE_BUMP. each side must be a power of two
 * from 8 to 1024. the sides must be equal, but for a rectangle, a stride or an
 * unmipmapped palettized type */
KMSTATUS njCheckTextureFormatLow(NJS_TEXSURFACE *surface, Sint32 width,
                                 Sint32 height, Sint32 type)
{
    KMSTATUS status;
    Uint32 category;
    Uint32 format;

    status = KMSTATUS_SUCCESS;
    category = type & NJD_TEXFMT_TYPE_MASK;
    format = type & NJD_TEXFMT_COLOR_MASK;
    surface->Type = (Uint32)type << TEXSURFACE_FORMAT_SHIFT;
    if (category == KM_TEXTURE_SMALLVQ || category == KM_TEXTURE_SMALLVQ_MM) {
        surface->Type |= KM_SURFACETYPE_SMALLVQ_TEXTURE;
    } else {
        surface->Type |= KM_SURFACETYPE_TEXTURE;
    }
    surface->BitDepth = KMI_BITDEPTH_16;
    if (category == KM_TEXTURE_PALETTIZE4 ||
        category == KM_TEXTURE_PALETTIZE4_MM) {
        surface->PixelFormat = KM_PIXELFORMAT_PALETTIZED_4BPP;
    } else if (category == KM_TEXTURE_PALETTIZE8 ||
               category == KM_TEXTURE_PALETTIZE8_MM) {
        surface->PixelFormat = KM_PIXELFORMAT_PALETTIZED_8BPP;
    } else {
        switch (format) {
        case KM_TEXTURE_ARGB1555:
            surface->PixelFormat = KM_PIXELFORMAT_ARGB1555;
            break;
        case KM_TEXTURE_RGB565:
            surface->PixelFormat = KM_PIXELFORMAT_RGB565;
            break;
        case KM_TEXTURE_ARGB4444:
            surface->PixelFormat = KM_PIXELFORMAT_ARGB4444;
            break;
        case KM_TEXTURE_YUV422:
            surface->PixelFormat = KM_PIXELFORMAT_YUV422;
            break;
        case KM_TEXTURE_BUMP:
            surface->PixelFormat = KM_PIXELFORMAT_BUMP;
            break;
        default:
            status = KMSTATUS_INVALID_TEXTURE_TYPE;
        }
    }
    surface->nWidth = width;
    surface->nHeight = height;
    switch (width) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    switch (height) {
    case 8:
    case 16:
    case 32:
    case 64:
    case 128:
    case 256:
    case 512:
    case 1024:
        break;
    default:
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
        break;
    }
    if (category != KM_TEXTURE_RECTANGLE && category != KM_TEXTURE_STRIDE &&
        category != KM_TEXTURE_TWIDDLED_RECTANGLE &&
        category != KM_TEXTURE_PALETTIZE4 &&
        category != KM_TEXTURE_PALETTIZE8 && width != height) {
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    surface->fSurfaceFlags = 0;
    if (category == KM_TEXTURE_BMP_MM || category == KM_TEXTURE_TWIDDLED_MM ||
        category == KM_TEXTURE_VQ_MM || category == KM_TEXTURE_SMALLVQ_MM ||
        category == KM_TEXTURE_PALETTIZE4_MM ||
        category == KM_TEXTURE_PALETTIZE8_MM) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_MIPMAPED;
    }
    if (category == KM_TEXTURE_BMP || category == KM_TEXTURE_BMP_MM ||
        category == KM_TEXTURE_TWIDDLED || category == KM_TEXTURE_TWIDDLED_MM ||
        category == KM_TEXTURE_TWIDDLED_RECTANGLE) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    if (category == KM_TEXTURE_VQ || category == KM_TEXTURE_VQ_MM ||
        category == KM_TEXTURE_SMALLVQ || category == KM_TEXTURE_SMALLVQ_MM) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_VQ;
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    if (category == KM_TEXTURE_STRIDE) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_STRIDE;
    }
    if (category == KM_TEXTURE_PALETTIZE4 ||
        category == KM_TEXTURE_PALETTIZE4_MM ||
        category == KM_TEXTURE_PALETTIZE8 ||
        category == KM_TEXTURE_PALETTIZE8_MM) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_PALETTIZED;
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    if (category == KM_TEXTURE_TWIDDLED_MM_ALT) {
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_MIPMAPED;
        surface->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    /* @bug a small VQ texture with sides over 64 texels is not refused, and its
     * size is read past the ends of the SVQ tables. a refused texture's size is
     * taken too. a mipmapped or small VQ type looks it up at level -1 if
     * njGetTextureLevel has no level for the sides */
#ifdef NONMATCHING
    if (status != KMSTATUS_SUCCESS || ((category == KM_TEXTURE_SMALLVQ ||
                                        category == KM_TEXTURE_SMALLVQ_MM) &&
                                       width > KM_MAPSIZE_64)) {
        surface->TextureSize = 0;
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
#endif
    surface->TextureSize = njTextureSizeAddDummy(surface);
    return status;
}

/* log2 of the shorter of width and height, which the size tables are indexed
 * by. -1 unless that side is a power of two from 1 to 1024 */
Sint32 njGetTextureLevel(Uint32 width, Uint32 height)
{
    if (width >= height) {
        width = height;
    }
    switch (width) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 16:
        return 4;
    case 32:
        return 5;
    case 64:
        return 6;
    case 128:
        return 7;
    case 256:
        return 8;
    case 512:
        return 9;
    case 1024:
        return 10;
    }
    return -1;
}

/* the bytes to allocate for surface's texels. a mipmapped texture and an 8x8 VQ
 * get dummy bytes on top of the texels' own */
Uint32 njTextureSizeAddDummy(NJS_TEXSURFACE *surface)
{
    Uint32 size;

    if ((surface->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        size = njTextureSize_SVQ(surface);
    } else if (surface->fSurfaceFlags & KM_SURFACEFLAGS_VQ) {
        size = njTextureSize_VQ(surface);
    } else if (surface->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED) {
        size = njTextureSize_Palettized(surface);
    } else {
        size = njTextureSize_Normal(surface);
    }
    return size;
}

/* the bytes of a width by height texture of type, or 0 for a type not listed.
 * _nj_ImageByteSize counts a mipmap chain at 16 bits a texel. a VQ's indexes
 * take an eighth of that. an 8-bit palette takes a half and a 4-bit palette a
 * quarter */
Uint32 njCalcTextureSize(Uint32 width, Uint32 height, Uint32 type)
{
    Sint32 level;
    Uint32 category;

    level = njGetTextureLevel(width, height);
    category = type & NJD_TEXFMT_TYPE_MASK;
    switch (category) {
    case KM_TEXTURE_TWIDDLED:
    case KM_TEXTURE_TWIDDLED_RECTANGLE:
    case KM_TEXTURE_RECTANGLE:
    case KM_TEXTURE_STRIDE:
        return width * height * 2;
    case KM_TEXTURE_TWIDDLED_MM:
        return _nj_ImageByteSize[level];
    case KM_TEXTURE_VQ:
        return (width * height >> 2) + VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ:
        return _nj_SVQCodeBookSize[level] + _nj_SVQIndexSize[level];
        break;
    case KM_TEXTURE_VQ_MM:
        return ((_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 3) +
               VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ_MM:
        return _nj_SVQCodeBookSizeMM[level] + _nj_SVQIndexSizeMM[level];
    case KM_TEXTURE_PALETTIZE4:
        return width * height >> 1;
        break;
    case KM_TEXTURE_PALETTIZE4_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 2;
    case KM_TEXTURE_PALETTIZE8:
        return width * height;
        break;
    case KM_TEXTURE_PALETTIZE8_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 1;
    }
    return 0;
}

typedef struct {
    Uint32 type;
    Uint16 width;
    Uint16 height;
} PVRHeader;

/* njCalcTextureSize for header's type, width and height */
Uint32 njCalcTextureSize2(PVRHeader *header)
{
    Uint32 type;
    Uint32 width;
    Uint32 height;
    Sint32 level;
    Uint32 category;

    width = header->width;
    height = header->height;
    type = header->type;
    level = njGetTextureLevel(width, height);
    category = type & NJD_TEXFMT_TYPE_MASK;
    switch (category) {
    case KM_TEXTURE_TWIDDLED:
    case KM_TEXTURE_TWIDDLED_RECTANGLE:
    case KM_TEXTURE_RECTANGLE:
    case KM_TEXTURE_STRIDE:
        return width * height * 2;
    case KM_TEXTURE_TWIDDLED_MM:
        return _nj_ImageByteSize[level];
    case KM_TEXTURE_VQ:
        return (width * height >> 2) + VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ:
        return _nj_SVQCodeBookSize[level] + _nj_SVQIndexSize[level];
        break;
    case KM_TEXTURE_VQ_MM:
        return ((_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 3) +
               VQ_CODEBOOK;
        break;
    case KM_TEXTURE_SMALLVQ_MM:
        return _nj_SVQCodeBookSizeMM[level] + _nj_SVQIndexSizeMM[level];
    case KM_TEXTURE_PALETTIZE4:
        return width * height >> 1;
        break;
    case KM_TEXTURE_PALETTIZE4_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 2;
    case KM_TEXTURE_PALETTIZE8:
        return width * height;
        break;
    case KM_TEXTURE_PALETTIZE8_MM:
        return (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 1;
    }
    return 0;
}

Uint32 njTextureSize_Normal(NJS_TEXSURFACE *surface)
{
    Uint32 width;
    Uint32 height;
    Sint32 level;
    Uint32 size;

    width = surface->nWidth;
    height = surface->nHeight;
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        level = njGetTextureLevel(width, height);
        size = _nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE;
    } else {
        size = width * height * 2;
    }
    (void)surface->fSurfaceFlags;
    return size;
}

Uint32 njTextureSize_VQ(NJS_TEXSURFACE *surface)
{
    Uint32 width;
    Uint32 height;
    Sint32 level;
    Uint32 size;

    width = surface->nWidth;
    height = surface->nHeight;
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        level = njGetTextureLevel(width, height);
        size = ((_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 3) +
               VQ_MIP_PADDING;
    } else {
        size = width * height >> 2;
        if (surface->nWidth == 8 && surface->nHeight == 8) {
            size += 16;
        }
    }
    size += VQ_CODEBOOK;
    return size;
}

Uint32 njTextureSize_Palettized(NJS_TEXSURFACE *surface)
{
    Uint32 width;
    Uint32 height;
    Sint32 level;
    Uint32 size;

    width = surface->nWidth;
    height = surface->nHeight;
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        level = njGetTextureLevel(width, height);
        size = (_nj_ImageByteSize[level] + NJD_PVR_MM_DUMMYBYTE) >> 1;
        if (surface->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP) {
            size += 40;
        } else {
            size += 8;
        }
    } else {
        size = width * height;
    }
    if (surface->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP) {
        size >>= 1;
    }
    return size;
}

Uint32 njTextureSize_SVQ(NJS_TEXSURFACE *surface)
{
    Sint32 level;
    Uint32 size;

    level = njGetTextureLevel(surface->nWidth, surface->nHeight);
    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        size = _nj_SVQCodeBookSizeMM[level] + _nj_SVQIndexSizeMM[level] +
               VQ_MIP_PADDING;
    } else {
        size = _nj_SVQCodeBookSize[level] + _nj_SVQIndexSize[level];
    }
    return size;
}
