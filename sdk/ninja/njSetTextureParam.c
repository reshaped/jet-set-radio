#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

/* the bits the address's store clears in the texture word, 0 to 22. they
 * hold TEX_ADDRESS and TEX_PALETTE's low two bits */
#define CLEARED_FOR_ADDRESS 0x007fffff

/* how far each surface flag shifts to reach its bit of the texture word:
 * KM_SURFACEFLAGS_MIPMAPED to bit 31, KM_SURFACEFLAGS_VQ to TEX_VQ,
 * KM_SURFACEFLAGS_TWIDDLED, inverted, to TEX_NOT_TWIDDLED, and
 * KM_SURFACEFLAGS_STRIDE to TEX_STRIDE */
#define MIPMAPED_TO_TEX 31
#define VQ_TO_TEX 27
#define TWIDDLED_TO_TEX 24
#define STRIDE_TO_TEX 21

/* the bits of tex->bank that go to TEX_PALETTE. a 4-bit palettized texture
 * takes bits 0 to 5, and an 8-bit one only bits 4 and 5 */
#define BANK_MASK_4BPP 0x3f
#define BANK_MASK_8BPP 0x30

Uint32 ConvertUVnum(Uint32 size);

/* the TSP size code of size, log2(size) - 3, for a power of two from 8 to
 * 1024. any other size comes back unchanged */
Uint32 ConvertUVnum(Uint32 size)
{
    if (size == 8) {
        size = 0;
    } else if (size == 16) {
        size = 1;
    } else if (size == 32) {
        size = 2;
    } else if (size == 64) {
        size = 3;
    } else if (size == 128) {
        size = 4;
    } else if (size == 256) {
        size = 5;
    } else if (size == 512) {
        size = 6;
    } else if (size == 1024) {
        size = 7;
    }
    return size;
}

void njSetTextureParam(NJS_TEXMEMLIST *tex)
{
    register NJS_TEXSURFACE *surface = &tex->texinfo.texsurface;
    register Uint32 param;
    Int format;
    Int bank;

    param = ConvertUVnum(surface->nWidth) << TSP_U_SIZE_SHIFT;
    param = (param & ~TSP_V_SIZE) | ConvertUVnum(surface->nHeight);
    tex->tspparambuffer = param;
    param = (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED)
            << MIPMAPED_TO_TEX;
    param = (param & ~TEX_VQ) |
            ((surface->fSurfaceFlags & KM_SURFACEFLAGS_VQ) << VQ_TO_TEX);
    param = (param & ~TEX_FORMAT) | (surface->PixelFormat & TEX_FORMAT);
    param = (param & ~TEX_NOT_TWIDDLED) |
            ((~(surface->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &
              KM_SURFACEFLAGS_TWIDDLED)
             << TWIDDLED_TO_TEX);
    param =
        (param & ~TEX_STRIDE) |
        ((surface->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) << STRIDE_TO_TEX);
    param = (param & ~CLEARED_FOR_ADDRESS) |
            ((Uint32)surface->pSurface >> TEX_ADDRESS_SHIFT);
    format = (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
             NJD_TEXFMT_TYPE_MASK;
    switch (format) {
    case NJD_TEXFMT_PALETTIZE4:
    case NJD_TEXFMT_PALETTIZE4_MM:
        bank = tex->bank & BANK_MASK_4BPP;
        param = (param & ~TEX_PALETTE) | (bank << TEX_PALETTE_SHIFT);
        break;
    case NJD_TEXFMT_PALETTIZE8:
    case NJD_TEXFMT_PALETTIZE8_MM:
        bank = tex->bank & BANK_MASK_8BPP;
        param = (param & ~TEX_PALETTE) | (bank << TEX_PALETTE_SHIFT);
        break;
    }
    tex->texparambuffer = param;
}
