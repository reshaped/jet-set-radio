#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "ninja/njpvr.h"
#include "ninja/njtexload_jgr.h"
#include "ninja/njtexlow_jgr.h"

/* where video memory's 64-bit view starts. a texture's pSurface is its
 * offset in that view */
#define VIEW_64BIT 0xa4000000
/* the bytes of a 1024 by 1024 texture's 16-bit mipmaps, _nj_ImageByteSize[10].
 * the NJD_PVR_MM_DUMMYBYTE that njTextureSize_Normal adds is left out */
#define MIPMAP_BYTES_1024 0x2aaaac
#define TWIDDLED_MIPMAPS (KM_SURFACEFLAGS_MIPMAPED | KM_SURFACEFLAGS_TWIDDLED)

void njTexMemCopy(void *dst, void *src, Uint32 size);

/* kmLoadTexturePart refuses a small VQ surface, so njLoadTexturePartLowOld
 * passes it this surface for one instead. kmLoadTexturePart loads a twiddled
 * surface with mipmaps from MIPMAP16_START, 4 bytes in. so pSurface is set one
 * Uint32 before the texture, and the load starts at the texture's first byte.
 * the dummy's TextureSize is far past any small VQ texture's end. so the size
 * asked for alone bounds the load */
NJS_TEXSURFACE _nj_dummy_texsurface = {
    0, 0, 0, 1024, 1024, MIPMAP_BYTES_1024, TWIDDLED_MIPMAPS, NULL, NULL, NULL};

Uint32 *njLoadPvrHeader(NJS_PVRHEADERDATA *header, Uint32 *globalIndex,
                        Uint32 *data)
{
    Uint32 name;
    Uint32 size;

    *globalIndex = -1;
    do {
        name = *data++;
        switch (name) {
        case PVRT:
            data++;
            njMemCopy(header, data, sizeof(*header));
            data += sizeof(*header) / sizeof(*data);
            break;
        case GBIX:
            size = *data++;
            *globalIndex = *data;
            data += size / sizeof(*data);
            break;
        default:
            return NULL;
        }
    } while (name != PVRT);
    return data;
}

Sint32 njGetTexSurface(NJS_TEXMEMLIST *tex, NJS_PVRHEADERDATA *header)
{
    NJS_TEXSURFACE *surface;
    Sint32 width;
    Sint32 height;
    Sint32 type;

    surface = &tex->texinfo.texsurface;
    width = header->nWidth;
    height = header->nHeight;
    type = header->nTextureType;
    if (njCreateTextureSurface(surface, width, height, type)) {
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        return -1;
    }
    return 1;
}

Sint32 njLoadTexturePartLow(NJS_TEXMEMLIST *tex, Uint32 *data, Uint32 offset,
                            Uint32 size)
{
    if (njLoadTexturePart(&tex->texinfo.texsurface, data, offset, size)) {
        _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
        return -1;
    }
    return 1;
}

Sint32 njLoadTexturePartLowOld(NJS_TEXMEMLIST *tex, Uint32 *data, Uint32 offset,
                               Uint32 size)
{
    /* @bug the condition tests bits, and KM_TEXTURE_SMALLVQ_MM has
     * KM_TEXTURE_TWIDDLED's bit too. every type with that bit passes, and its
     * load is bounded by the dummy's size, not its own */
    if ((tex->texinfo.texsurface.Type &
         (KM_TEXTURE_SMALLVQ << TEXSURFACE_FORMAT_SHIFT)) ||
        (tex->texinfo.texsurface.Type &
         (KM_TEXTURE_SMALLVQ_MM << TEXSURFACE_FORMAT_SHIFT))) {
        _nj_dummy_texsurface.pSurface = tex->texinfo.texsurface.pSurface - 1;
        if (kmLoadTexturePart((PKMSURFACEDESC)&_nj_dummy_texsurface, data,
                              offset, size)) {
            _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
            return -1;
        }
    } else {
        if (kmLoadTexturePart((PKMSURFACEDESC)&tex->texinfo.texsurface, data,
                              offset, size)) {
            _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
            return -1;
        }
    }
    return 1;
}

Sint32 njReadTexturePartLow(NJS_TEXMEMLIST *tex, Uint32 *data, Uint32 offset,
                            Uint32 size)
{
    Uint8 *src;

    if (tex == NULL) {
        return -1;
    }
    src = (Uint8 *)((Uint32)tex->texinfo.texsurface.pSurface | VIEW_64BIT) +
          offset;
    njTexMemCopy(data, src, size);
    return 1;
}

#ifdef JGR_SELECTOR
void njReleaseTextureLow(NJS_TEXMEMLIST *tex)
{
    kmFreeTexture((PKMSURFACEDESC)&tex->texinfo.texsurface);
}
#else
Sint32 njReleaseTextureLow(NJS_TEXMEMLIST *tex)
{
    if (kmFreeTexture((PKMSURFACEDESC)&tex->texinfo.texsurface)) {
        return -1;
    }
    return 1;
}
#endif

Sint32 njLoadTextureFinishDMA(void)
{
    if (kmQueryFinishLastTextureDMA() == 0) {
        return 1;
    }
    return -1;
}
