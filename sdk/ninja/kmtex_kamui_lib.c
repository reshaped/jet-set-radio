/* Kamui's texture surfaces: allocation, loading, reading back and freeing */
#include <kamui.h>
#include <sg_xpt.h>

/* the bytes of a VQ texture's codebook. its indices start this far into its
 * surface. a small VQ texture's indices start there too, though its codebook
 * can be shorter */
#define CODEBOOK_SIZE 0x800

/* a 16-bit twiddled texture with mipmaps loads and reads back from this byte
 * of its surface on. no level lies in the bytes before it */
#define MIPMAP16_START 4

/* the padding after a VQ texture's indices, in bytes. it brings the surface
 * to a multiple of 32 bytes. VQ_MIPMAP_PAD pads one with mipmaps, and
 * VQ_8X8_PAD one of 8 by 8 texels without them */
#define VQ_MIPMAP_PAD 10
#define VQ_8X8_PAD 16
/* the padding of a palettized texture with mipmaps, in texels, at 8 bits and
 * at 4. it brings the surface to a multiple of 32 bytes. it lies before the
 * first level and after the last. at 4 bits, one texel of it fills out the 1
 * by 1 level's byte */
#define PALETTE8_MIPMAP_PAD 11
#define PALETTE4_MIPMAP_PAD 43
/* a square plain texture's 1 by 1 level takes PLAIN_1X1_TEXELS texels with
 * mipmaps, 3 of them padding. a plain texture is neither VQ nor palettized */
#define PLAIN_1X1_TEXELS 4
/* a VQ texture's 2 by 2 level takes VQ_SMALLEST_BYTES with mipmaps, the byte
 * before it included. the 1 by 1 level has no index */
#define VQ_SMALLEST_BYTES 2

/* the bytes in each unit of kmLoadTextureBlock's nBlockSize */
#define BLOCK_SIZE_UNIT 32

/* a texture type's kind byte and its format byte */
#define TEXTURE_KIND 0xff00
#define TEXTURE_FORMAT 0xff

/* the video chip's registers, as the offsets kmiReadRegister and
 * kmiWriteRegister take */
#define TEXTURE_CONTROL 0x0e4
#define TA_YUV_BASE 0x148
#define TA_YUV_CONTROL 0x14c

/* TA_YUV_CONTROL's fields. the last macroblock column is in bits 0 to 5, and
 * the last row in bits 8 to 13. bit 16 selects a run of textures rather than
 * one, and bit 24 a 4:2:2 source rather than 4:2:0 */
#define YUV_LAST 0x3f
#define YUV_ROW_SHIFT 8
#define YUV_TEXTURES_SHIFT 16
#define YUV_422_SHIFT 24

/* the bits of pSurface that kmLoadYUVTexture writes to TA_YUV_BASE. they hold
 * a multiple of 8 below 16 MB */
#define YUV_BASE_BITS 0x00fffff8

/* a macroblock's side in texels, and its bytes in a 4:2:0 and a 4:2:2
 * source */
#define MACROBLOCK_SIDE 16
#define MACROBLOCK_420 384
#define MACROBLOCK_422 512

/* the tile accelerator's YUV converter input, as kmiDMAtoTARequest's target */
#define TA_YUV_CONVERTER 0x10800000

static KMSTATUS describe_surface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                 KMINT32 nHeight, KMTEXTURETYPE nTextureType);
static int texture_level(int width, int height);
static void set_surface_size(PKMSURFACEDESC surface);
static KMDWORD plain_size(PKMSURFACEDESC surface);
static KMDWORD vq_size(PKMSURFACEDESC surface);
static KMDWORD palette_size(PKMSURFACEDESC surface);
static KMDWORD small_vq_size(PKMSURFACEDESC surface);
static KMINT32 load_mipmap16(KMDWORD offset, PKMDWORD texture, int width);
static KMINT32 get_mipmap16(PKMDWORD texture, KMDWORD offset, int width);
static KMINT32 load_small_vq(KMDWORD offset, KMBYTE *texture, int width,
                             KMDWORD flags);
static KMINT32 get_small_vq(KMBYTE *texture, KMDWORD offset, int width,
                            KMDWORD flags);
static KMSTATUS reload_palette4(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width);
static KMSTATUS reload_palette8(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width);
static KMSTATUS reload_mipmap16(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width);
static KMSTATUS reload_vq(PKMSURFACEDESC surface, KMBYTE *texture, int width);
static int nearest_3_bits(KMBYTE value);

/* a small VQ texture's levels, up to 64 texels, the largest side kmiVQalloc
 * has a page for */
#define SMALL_VQ_LEVELS 7

/* the bytes of a small VQ texture's codebook, without mipmaps and with them */
static const KMDWORD small_codebook_size[SMALL_VQ_LEVELS] = {
    0, 0, 0, 128, 128, 256, 1024,
};
static const KMDWORD small_codebook_mipmap_size[SMALL_VQ_LEVELS] = {
    0, 0, 0, 128, 128, 512, 2048,
};
/* a level's offset in the surface of a 16-bit twiddled texture with mipmaps,
 * and its bytes */
static const KMDWORD level16_offset[MIPMAP_LEVELS] = {
    6, 8, 16, 48, 176, 688, 2736, 10928, 43696, 174768, 699056,
};
static const KMDWORD level16_size[MIPMAP_LEVELS] = {
    2, 8, 32, 128, 512, 2048, 8192, 32768, 131072, 524288, 2097152,
};
/* the bytes from MIPMAP16_START to the end of a level, in a 16-bit twiddled
 * texture with mipmaps. get_mipmap16 reads back the entry for the texture's
 * own level. the entries below level 3 are 0, since describe_surface takes no
 * smaller texture */
static const KMDWORD mipmap16_size[MIPMAP_LEVELS] = {
    0, 0, 0, 172, 684, 2732, 10924, 43692, 174764, 699052, 2796204,
};
/* 1 for an odd level and 0 for an even one. no code reads it, but the image
 * holds it among these tables */
static const KMDWORD level_parity[MIPMAP_LEVELS] = {0, 1, 0, 1, 0, 1,
                                                    0, 1, 0, 1, 0};
/* the index bytes of a VQ level, one for every 2 by 2 texels */
static const KMDWORD vq_level_size[MIPMAP_LEVELS] = {
    0, 1, 4, 16, 64, 256, 1024, 4096, 16384, 65536, 262144,
};
/* where a level's indices end in a VQ texture with mipmaps, counted from
 * CODEBOOK_SIZE. the next level's indices start there */
static const KMDWORD vq_level_end[MIPMAP_LEVELS] = {
    1, 2, 6, 22, 86, 342, 1366, 5462, 21846, 87382, 349526,
};
/* a level's offset in the surface of an 8-bit palettized texture with
 * mipmaps, and its bytes */
static const KMDWORD level8_offset[MIPMAP_LEVELS] = {
    3, 4, 8, 24, 88, 344, 1368, 5464, 21848, 87384, 349528,
};
static const KMDWORD level8_size[MIPMAP_LEVELS] = {
    1, 4, 16, 64, 256, 1024, 4096, 16384, 65536, 262144, 1048576,
};
/* a level's offset in the surface of a 4-bit palettized texture with
 * mipmaps, and its bytes */
static const KMDWORD level4_offset[MIPMAP_LEVELS] = {
    1, 2, 4, 12, 44, 172, 684, 2732, 10924, 43692, 174764,
};
static const KMDWORD level4_size[MIPMAP_LEVELS] = {
    1, 2, 8, 32, 128, 512, 2048, 8192, 32768, 131072, 524288,
};

KMSTATUS kmSetStrideWidth(KMINT32 nWidth)
{
    int stride = (nWidth & (STRIDE << STRIDE_SHIFT)) >> STRIDE_SHIFT;
    KMDWORD value;

    value = (kmiReadRegister(TEXTURE_CONTROL) & ~STRIDE) | stride;
    kmiWriteRegister(TEXTURE_CONTROL, value);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmCreateTextureSurface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                KMINT32 nHeight, KMTEXTURETYPE nTextureType)
{
    KMSTATUS status;

    status = describe_surface(pSurfaceDesc, nWidth, nHeight, nTextureType);
    if (status != KMSTATUS_SUCCESS) {
        return status;
    }
    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        status = kmiVQalloc(pSurfaceDesc);
    } else {
        status = kmiTXalloc(pSurfaceDesc->uSize.dwTextureSize, pSurfaceDesc);
    }
    if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
        kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
    }
    return status;
}

KMSTATUS kmCreateCombinedTextureSurface(PKMSURFACEDESC pSurfaceDesc1,
                                        PKMSURFACEDESC pSurfaceDesc2,
                                        KMINT32 nWidth, KMINT32 nHeight,
                                        KMTEXTURETYPE nTextureType)
{
    KMSTATUS status;

    status = describe_surface(pSurfaceDesc1, nWidth, nHeight, nTextureType);
    if (status != KMSTATUS_SUCCESS) {
        return status;
    }
    pSurfaceDesc2->SurfaceType = pSurfaceDesc1->SurfaceType;
    pSurfaceDesc2->BitDepth = pSurfaceDesc1->BitDepth;
    pSurfaceDesc2->PixelFormat = pSurfaceDesc1->PixelFormat;
    pSurfaceDesc2->u0.USize = pSurfaceDesc1->u0.USize;
    pSurfaceDesc2->u1.VSize = pSurfaceDesc1->u1.VSize;
    pSurfaceDesc2->uSize.dwTextureSize = pSurfaceDesc1->uSize.dwTextureSize;
    pSurfaceDesc2->fSurfaceFlags = pSurfaceDesc1->fSurfaceFlags;
    if ((pSurfaceDesc1->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        status = kmiVQalloc(pSurfaceDesc1);
        if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
            kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
        } else {
            status = kmiVQalloc(pSurfaceDesc2);
            if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
                kmiVQFBfree(pSurfaceDesc1);
                kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
            }
        }
    } else {
        status = kmiTXalloc(pSurfaceDesc1->uSize.dwTextureSize, pSurfaceDesc1);
        if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
            kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
        } else {
            status =
                kmiTXalloc(pSurfaceDesc2->uSize.dwTextureSize, pSurfaceDesc2);
            if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
                kmiFBfree((KMINT32)pSurfaceDesc1->pSurface);
                kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
            }
        }
    }
    return status;
}

/* one kmiTXalloc finds room for all nTexture surfaces side by side, in one
 * run of texture memory. the run is freed immediately. kmiABSalloc then
 * allocates each surface's part of it, at the part's own address */
KMSTATUS kmCreateContiguousTextureSurface(PKMSURFACEDESC pSurfaceDesc,
                                          KMINT32 nTexture, KMINT32 nWidth,
                                          KMINT32 nHeight,
                                          KMTEXTURETYPE nTextureType)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMDWORD size;
    PKMDWORD next;
    int i;
    int j;

    status = describe_surface(pSurfaceDesc, nWidth, nHeight, nTextureType);
    if (status != KMSTATUS_SUCCESS) {
        return status;
    }
    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if (nTexture > 1) {
        for (i = 1; i < nTexture; i = i + 1) {
            pSurfaceDesc[i].SurfaceType = pSurfaceDesc->SurfaceType;
            pSurfaceDesc[i].BitDepth = pSurfaceDesc->BitDepth;
            pSurfaceDesc[i].PixelFormat = pSurfaceDesc->PixelFormat;
            pSurfaceDesc[i].u0.USize = pSurfaceDesc->u0.USize;
            pSurfaceDesc[i].u1.VSize = pSurfaceDesc->u1.VSize;
            pSurfaceDesc[i].uSize.dwTextureSize =
                pSurfaceDesc->uSize.dwTextureSize;
            pSurfaceDesc[i].fSurfaceFlags = pSurfaceDesc->fSurfaceFlags;
        }
    }
    size = pSurfaceDesc->uSize.dwTextureSize * nTexture;
    status = kmiTXalloc(size, pSurfaceDesc);
    if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
        kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
    } else {
        next = pSurfaceDesc->pSurface;
        kmiFBfree((KMINT32)pSurfaceDesc->pSurface);
        for (i = 0; i < nTexture; i++) {
            pSurfaceDesc[i].pSurface = next;
            status = kmiABSalloc(pSurfaceDesc[i].uSize.dwTextureSize,
                                 &pSurfaceDesc[i]);
            next += pSurfaceDesc[i].uSize.dwTextureSize / sizeof(KMDWORD);
            if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
                pSurfaceDesc += i;
                /* @bug every pass gives kmiFBfree the surface that found no
                 * memory. the i surfaces before it keep theirs */
                for (j = 0; j < i; j++) {
                    kmiFBfree((KMINT32)pSurfaceDesc->pSurface);
                }
                kmiDefaultInterruptHandler(TEXTURE_OVERFLOW_CALLBACK);
                return status;
            }
        }
    }
    return status;
}

KMSTATUS kmLoadTexture(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                       KMBOOLEAN fAutoMipMap, KMBOOLEAN fDither)
{
    if (fAutoMipMap == TRUE || fDither == TRUE) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        load_small_vq((KMDWORD)pSurfaceDesc->pSurface, (KMBYTE *)pTexture,
                      pSurfaceDesc->u0.USize, pSurfaceDesc->fSurfaceFlags);
    } else if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED)) {
        load_mipmap16((KMDWORD)pSurfaceDesc->pSurface, pTexture,
                      pSurfaceDesc->u0.USize);
    } else {
        kmiCopyToFrameBuffer((KMDWORD)pSurfaceDesc->pSurface, pTexture,
                             pSurfaceDesc->uSize.dwTextureSize);
    }
    if (0) {
        nearest_3_bits(0);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmLoadTextureBlock(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                            KMUINT32 nBlockNum, KMUINT32 nBlockSize)
{
    KMDWORD start;
    KMDWORD rest;

    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    } else if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED)) {
        start = MIPMAP16_START;
    } else {
        start = 0;
    }
    nBlockSize *= BLOCK_SIZE_UNIT;
    start += nBlockNum * nBlockSize;
    rest = pSurfaceDesc->uSize.dwTextureSize - start;
    if (start >= pSurfaceDesc->uSize.dwTextureSize) {
        return KMSTATUS_INVALID_BLOCKNUMBER;
    }
    if (rest > nBlockSize) {
        rest = nBlockSize;
    }
    start += (KMDWORD)pSurfaceDesc->pSurface;
    kmiCopyToFrameBuffer(start, pTexture, rest);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmLoadTexturePart(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                           KMUINT32 nOffset, KMUINT32 nSize)
{
    KMDWORD position;
    KMDWORD skip;
    KMDWORD start;
    KMDWORD rest;

    position = nOffset & ~3;
    nSize &= ~3;
    if (nSize == 0) {
        return KMSTATUS_SUCCESS;
    }
    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    } else if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED)) {
        skip = MIPMAP16_START;
    } else {
        skip = 0;
    }
    start = position + skip;
    rest = pSurfaceDesc->uSize.dwTextureSize - start;
    if (start >= pSurfaceDesc->uSize.dwTextureSize) {
        return KMSTATUS_INVALID_ADDRESS;
    }
    if (rest > nSize) {
        rest = nSize;
    }
    start += (KMDWORD)pSurfaceDesc->pSurface;
    kmiCopyToFrameBuffer(start, pTexture, rest);
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmLoadRectangleTexturePart(PKMSURFACEDESC pSurfaceDesc,
                                    PKMDWORD pTexture, KMUINT32 width,
                                    KMUINT32 height, KMUINT32 dst_X,
                                    KMUINT32 dst_Y, KMUINT32 src_X,
                                    KMUINT32 src_Y, KMUINT32 src_U)
{
    KMDWORD destination;
    KMDWORD row;
    KMDWORD pitch;
    KMDWORD source_pitch;
    KMDWORD texels;
    PKMDWORD source;
    KMUINT32 y;

    if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED)) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    texels = pSurfaceDesc->u0.USize;
    pitch = texels;
    pitch <<= 1;
    row = width * 2;
    destination = (dst_Y * pitch) + (dst_X * 2);
    destination += (KMDWORD)pSurfaceDesc->pSurface;
    if (src_U == 0) {
        source = pTexture;
        source_pitch = row;
    } else {
        source_pitch = src_U * 2;
        source = pTexture + (((src_Y * source_pitch) + (src_X * 2)) / 4);
    }
    for (y = 0; y < height; y++) {
        kmiCopyToFrameBuffer(destination, source, row);
        destination += pitch;
        source += source_pitch / 4;
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmLoadYUVTexture(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture,
                          KMINT32 nWidth, KMINT32 nHeight, KMINT32 nFormat,
                          KMBOOLEAN bWaitEndOfDMA)
{
    KMBOOLEAN yuv422;
    KMBOOLEAN several;
    KMDWORD last_column;
    KMDWORD last_row;
    KMDWORD blocks;
    KMDWORD size;
    KMDWORD control;
    KMDWORD dma;
    PKMDWORD handle;
    KMSTATUS result;

    if ((KMDWORD)pTexture & (CACHE_LINE - 1)) {
        return KMSTATUS_INVALID_ADDRESS;
    }
    /* @bug the last test passes any format that shares a bit with
     * KM_PIXELFORMAT_YUV422, as KM_PIXELFORMAT_RGB565 and
     * KM_PIXELFORMAT_ARGB4444 do */
    if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) ||
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED) ||
        !(pSurfaceDesc->PixelFormat & KM_PIXELFORMAT_YUV422)) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    switch (nFormat) {
    case KM_TEXTURE_YUV420:
        yuv422 = FALSE;
        break;
    case KM_TEXTURE_YUV422:
        yuv422 = TRUE;
        break;
    default:
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if (nWidth < 1 || nWidth > YUV_LAST + 1) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if (nHeight < 1 || nHeight > YUV_LAST + 1) {
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    if (nWidth * nHeight >= 2) {
        several = TRUE;
        last_column = nWidth - 1;
        last_row = nHeight - 1;
    } else {
        several = FALSE;
        last_column = (pSurfaceDesc->u0.USize / MACROBLOCK_SIDE) - 1;
        last_row = (pSurfaceDesc->u1.VSize / MACROBLOCK_SIDE) - 1;
    }
    blocks = (last_column + 1) * (last_row + 1);
    if (!yuv422) {
        if (!several) {
            size = blocks * MACROBLOCK_420;
        } else {
            size = nWidth * nHeight * MACROBLOCK_420;
        }
    } else {
        if (!several) {
            size = blocks * MACROBLOCK_422;
        } else {
            size = nWidth * nHeight * MACROBLOCK_422;
        }
    }
    control = (yuv422 & 1) << YUV_422_SHIFT |
              (several & 1) << YUV_TEXTURES_SHIFT |
              (last_row & YUV_LAST) << YUV_ROW_SHIFT | (last_column & YUV_LAST);
    kmiWriteRegister(TA_YUV_CONTROL, control);
    kmiWriteRegister(TA_YUV_BASE,
                     (KMDWORD)pSurfaceDesc->pSurface & YUV_BASE_BITS);
    result = DMA_QUEUE_FULL;
    while (result == DMA_QUEUE_FULL) {
        result = kmiDMAtoTARequest(TA_YUV_CONVERTER, pTexture, size,
                                   DMA_SECOND_QUEUE | DMA_SOURCE_UP, &handle);
        /* @bug kmiDMAtoTARequest sets handle only when it returns
         * DMA_QUEUED. after any other result this reads through an unset
         * pointer */
        dma = *handle;
    }
    if (result != DMA_QUEUED) {
        return KMSTATUS_HARDWARE_NOT_PRESENTED;
    }
    if (bWaitEndOfDMA == TRUE) {
        kmiWaitForFinishDMA(dma);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmLoadVQCodebook(PKMSURFACEDESC pSurfaceDesc, PKMDWORD pTexture)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMDWORD size;
    int level;

    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        level = texture_level(pSurfaceDesc->u0.USize, pSurfaceDesc->u0.USize);
        if (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
            size = small_codebook_mipmap_size[level];
        } else {
            size = small_codebook_size[level];
        }
        kmiCopyToFrameBuffer((KMDWORD)pSurfaceDesc->pSurface, pTexture, size);
    } else if (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) {
        kmiCopyToFrameBuffer((KMDWORD)pSurfaceDesc->pSurface, pTexture,
                             CODEBOOK_SIZE);
    } else {
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    return status;
}

KMSTATUS kmFreeTexture(PKMSURFACEDESC pSurfaceDesc)
{
    KMSTATUS status;

    if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        status = kmiVQFBfree(pSurfaceDesc);
    } else {
        status = kmiFBfree((KMINT32)pSurfaceDesc->pSurface);
    }
    return status;
}

KMSTATUS kmGetFreeTextureMem(PKMUINT32 pSizeOfTexture,
                             PKMUINT32 pMaxBlockSizeOfTexture)
{
    KMINT32 bank0;
    KMINT32 bank1;
    KMINT32 vq;
    KMINT32 largest;
    KMSTATUS status;

    status = kmiFBgetfreemem(&bank0, &bank1, &vq, &largest);
    *pSizeOfTexture = bank0 + bank1 + vq;
    *pMaxBlockSizeOfTexture = largest;
    return status;
}

KMSTATUS kmReLoadMipmap(PKMSURFACEDESC pSurfaceDesc, PKMVOID pTexture,
                        KMINT32 nMipmapCount)
{
    KMSTATUS status;

    if (pSurfaceDesc->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP &&
        (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED)) {
        status = reload_palette4(pSurfaceDesc, pTexture, nMipmapCount);
    } else if (pSurfaceDesc->PixelFormat == KM_PIXELFORMAT_PALETTIZED_8BPP &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED)) {
        status = reload_palette8(pSurfaceDesc, pTexture, nMipmapCount);
    } else if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
               KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        /* @bug neither VQ branch tests KM_SURFACEFLAGS_MIPMAPED, as the
         * others do. reload_vq writes into a VQ texture without mipmaps at
         * the offsets of one with them */
        status = reload_vq(pSurfaceDesc, pTexture, nMipmapCount);
    } else if (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) {
        status = reload_vq(pSurfaceDesc, pTexture, nMipmapCount);
    } else if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED)) {
        status = reload_mipmap16(pSurfaceDesc, pTexture, nMipmapCount);
    } else {
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    return status;
}

/* video memory has two views, which kamui.h describes at pSurface. a frame
 * buffer's pSurface is an offset in the 32-bit view, which
 * kmiCopyFromPVRMemory reads. a texture's is an offset in the 64-bit view,
 * which kmiCopyFromFrameBuffer reads */
KMSTATUS kmGetTexture(PKMDWORD pTexture, PKMSURFACEDESC pSurfaceDesc)
{
    if ((pSurfaceDesc->SurfaceType & 3) == KM_SURFACETYPE_FRAMEBUFFER) {
        kmiCopyFromPVRMemory(pTexture, pSurfaceDesc->pSurface,
                             pSurfaceDesc->uSize.dwTextureSize);
    } else if ((pSurfaceDesc->SurfaceType & SURFACE_TYPE_BITS) ==
               KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        get_small_vq((KMBYTE *)pTexture, (KMDWORD)pSurfaceDesc->pSurface,
                     pSurfaceDesc->u0.USize, pSurfaceDesc->fSurfaceFlags);
    } else if ((pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) &&
               (pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_VQ) &&
               !(pSurfaceDesc->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED)) {
        get_mipmap16(pTexture, (KMDWORD)pSurfaceDesc->pSurface,
                     pSurfaceDesc->u0.USize);
    } else {
        kmiCopyFromFrameBuffer(pTexture, (KMDWORD)pSurfaceDesc->pSurface,
                               pSurfaceDesc->uSize.dwTextureSize);
    }
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmGarbageCollectTexture(void)
{
    KMSTATUS status;

    kmiFBSortQueue();
    status = kmiFBGarbageCollect();
    return status;
}

/* describe an nWidth by nHeight texture of nTextureType in pSurfaceDesc,
 * filling every field before pSurface. the texture must meet three rules:
 * - each side is a power of two from 8 to 1024;
 * - the sides are equal, unless the kind is KM_TEXTURE_RECTANGLE,
 *   KM_TEXTURE_STRIDE, KM_TEXTURE_TWIDDLED_RECTANGLE, KM_TEXTURE_PALETTIZE4
 *   or KM_TEXTURE_PALETTIZE8;
 * - a kind that isn't palettized has a format from KM_TEXTURE_ARGB1555 to
 *   KM_TEXTURE_BUMP.
 *
 * it returns KMSTATUS_INVALID_TEXTURE_TYPE for a texture that breaks a rule,
 * and KMSTATUS_SUCCESS otherwise. the fields are filled either way, but a
 * format out of that range leaves PixelFormat as it was */
static KMSTATUS describe_surface(PKMSURFACEDESC pSurfaceDesc, KMINT32 nWidth,
                                 KMINT32 nHeight, KMTEXTURETYPE nTextureType)
{
    KMSTATUS status = KMSTATUS_SUCCESS;
    KMTEXTURETYPE kind = nTextureType & TEXTURE_KIND;
    KMTEXTURETYPE format = nTextureType & TEXTURE_FORMAT;

    if (kind == KM_TEXTURE_SMALLVQ || kind == KM_TEXTURE_SMALLVQ_MM) {
        pSurfaceDesc->SurfaceType = KM_SURFACETYPE_SMALLVQ_TEXTURE;
    } else {
        pSurfaceDesc->SurfaceType = KM_SURFACETYPE_TEXTURE;
    }
    if (kind == KM_TEXTURE_PALETTIZE4 || kind == KM_TEXTURE_PALETTIZE4_MM) {
        if (kmiHardwareResource->palette_mode == KM_PALETTE_32BPP_ARGB8888) {
            pSurfaceDesc->BitDepth = KMI_BITDEPTH_32;
        } else {
            pSurfaceDesc->BitDepth = KMI_BITDEPTH_16;
        }
        pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_PALETTIZED_4BPP;
    } else if (kind == KM_TEXTURE_PALETTIZE8 ||
               kind == KM_TEXTURE_PALETTIZE8_MM) {
        if (kmiHardwareResource->palette_mode == KM_PALETTE_32BPP_ARGB8888) {
            pSurfaceDesc->BitDepth = KMI_BITDEPTH_32;
        } else {
            pSurfaceDesc->BitDepth = KMI_BITDEPTH_16;
        }
        pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_PALETTIZED_8BPP;
    } else {
        pSurfaceDesc->BitDepth = KMI_BITDEPTH_16;
        switch (format) {
        case KM_TEXTURE_ARGB1555:
            pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_ARGB1555;
            break;
        case KM_TEXTURE_RGB565:
            pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_RGB565;
            break;
        case KM_TEXTURE_ARGB4444:
            pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_ARGB4444;
            break;
        case KM_TEXTURE_YUV422:
            pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_YUV422;
            break;
        case KM_TEXTURE_BUMP:
            pSurfaceDesc->PixelFormat = KM_PIXELFORMAT_BUMP;
            break;
        default:
            status = KMSTATUS_INVALID_TEXTURE_TYPE;
            break;
        }
    }
    pSurfaceDesc->u0.USize = nWidth;
    pSurfaceDesc->u1.VSize = nHeight;
    switch (nWidth) {
    case KM_MAPSIZE_8:
    case KM_MAPSIZE_16:
    case KM_MAPSIZE_32:
    case KM_MAPSIZE_64:
    case KM_MAPSIZE_128:
    case KM_MAPSIZE_256:
    case KM_MAPSIZE_512:
    case KM_MAPSIZE_1024:
        break;
    default:
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
        break;
    }
    switch (nHeight) {
    case KM_MAPSIZE_8:
    case KM_MAPSIZE_16:
    case KM_MAPSIZE_32:
    case KM_MAPSIZE_64:
    case KM_MAPSIZE_128:
    case KM_MAPSIZE_256:
    case KM_MAPSIZE_512:
    case KM_MAPSIZE_1024:
        break;
    default:
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
        break;
    }
    if (kind != KM_TEXTURE_RECTANGLE && kind != KM_TEXTURE_STRIDE &&
        kind != KM_TEXTURE_TWIDDLED_RECTANGLE &&
        kind != KM_TEXTURE_PALETTIZE4 && kind != KM_TEXTURE_PALETTIZE8 &&
        nWidth != nHeight) {
        status = KMSTATUS_INVALID_TEXTURE_TYPE;
    }
    pSurfaceDesc->fSurfaceFlags = 0;
    if (kind == KM_TEXTURE_BMP_MM || kind == KM_TEXTURE_TWIDDLED_MM ||
        kind == KM_TEXTURE_VQ_MM || kind == KM_TEXTURE_SMALLVQ_MM ||
        kind == KM_TEXTURE_PALETTIZE4_MM || kind == KM_TEXTURE_PALETTIZE8_MM) {
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_MIPMAPED;
    }
    if (kind == KM_TEXTURE_BMP || kind == KM_TEXTURE_BMP_MM ||
        kind == KM_TEXTURE_TWIDDLED || kind == KM_TEXTURE_TWIDDLED_MM ||
        kind == KM_TEXTURE_TWIDDLED_RECTANGLE) {
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    if (kind == KM_TEXTURE_VQ || kind == KM_TEXTURE_VQ_MM ||
        kind == KM_TEXTURE_SMALLVQ || kind == KM_TEXTURE_SMALLVQ_MM) {
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_VQ;
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    if (kind == KM_TEXTURE_STRIDE) {
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_STRIDE;
    }
    if (kind == KM_TEXTURE_PALETTIZE4 || kind == KM_TEXTURE_PALETTIZE4_MM ||
        kind == KM_TEXTURE_PALETTIZE8 || kind == KM_TEXTURE_PALETTIZE8_MM) {
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_PALETTIZED;
        pSurfaceDesc->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }
    /* @bug the checks above pass a small VQ texture of up to 1024 texels on a
     * side. the codebook tables end at 64, and small_vq_size reads past them
     * for a larger one */
#ifdef NONMATCHING
    /* the port refuses that texture, with a size of 0 */
    if ((kind == KM_TEXTURE_SMALLVQ || kind == KM_TEXTURE_SMALLVQ_MM) &&
        (nWidth > KM_MAPSIZE_64 || nHeight > KM_MAPSIZE_64)) {
        pSurfaceDesc->uSize.dwTextureSize = 0;
        return KMSTATUS_INVALID_TEXTURE_TYPE;
    }
#endif
    set_surface_size(pSurfaceDesc);
    return status;
}

/* the level of the shorter of width and height. only a power of two from 1 to
 * 1024 has one. any other side gives 3, the level of 8 texels */
static int texture_level(int width, int height)
{
    if (width >= height) {
        width = height;
    }
    switch (width) {
    case KM_MAPSIZE_1:
        return 0;
    case KM_MAPSIZE_2:
        return 1;
    case KM_MAPSIZE_4:
        return 2;
    case KM_MAPSIZE_8:
        return 3;
    case KM_MAPSIZE_16:
        return 4;
    case KM_MAPSIZE_32:
        return 5;
    case KM_MAPSIZE_64:
        return 6;
    case KM_MAPSIZE_128:
        return 7;
    case KM_MAPSIZE_256:
        return 8;
    case KM_MAPSIZE_512:
        return 9;
    case KM_MAPSIZE_1024:
        return 10;
    default:
        return 3;
    }
}

static void set_surface_size(PKMSURFACEDESC surface)
{
    KMDWORD size;

    if ((surface->SurfaceType & SURFACE_TYPE_BITS) ==
        KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        size = small_vq_size(surface);
    } else if (surface->fSurfaceFlags & KM_SURFACEFLAGS_VQ) {
        size = vq_size(surface);
    } else if (surface->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED) {
        size = palette_size(surface);
    } else {
        size = plain_size(surface);
    }
    surface->uSize.dwTextureSize = size;
}

/* the bytes of a texture that is neither VQ nor palettized. every level's
 * texels count, at 2 bytes each for KMI_BITDEPTH_16 and 4 for any other
 * depth. with mipmaps, a square texture's 1 by 1 level takes the room of
 * PLAIN_1X1_TEXELS */
static KMDWORD plain_size(PKMSURFACEDESC surface)
{
    KMDWORD u = surface->u0.USize;
    KMDWORD v = surface->u1.VSize;
    KMDWORD n;
    KMDWORD size = u * v;

    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += PLAIN_1X1_TEXELS;
        } else {
            size += u * v;
        }
    }
    if (surface->BitDepth == KMI_BITDEPTH_16) {
        size <<= 1;
    } else {
        size <<= 2;
    }
    return size;
}

/* the bytes of a VQ texture. CODEBOOK_SIZE of them are its codebook. each 2 by
 * 2 texels of every level then take an index byte. with mipmaps, the 2 by 2
 * level and the byte before it take VQ_SMALLEST_BYTES. VQ_MIPMAP_PAD bytes of
 * padding then follow the indices */
static KMDWORD vq_size(PKMSURFACEDESC surface)
{
    KMDWORD u = surface->u0.USize >> 1;
    KMDWORD v = surface->u1.VSize >> 1;
    KMDWORD n;
    KMDWORD size = u * v;

    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += VQ_SMALLEST_BYTES;
        } else {
            size += u * v;
        }
        size += VQ_MIPMAP_PAD;
    } else if (surface->u0.USize == KM_MAPSIZE_8 &&
               surface->u1.VSize == KM_MAPSIZE_8) {
        size += VQ_8X8_PAD;
    }
    size += CODEBOOK_SIZE;
    return size;
}

/* the bytes of a palettized texture. every texel of every level takes a byte
 * at 8 bits, and half a byte at 4. with mipmaps, PALETTE8_MIPMAP_PAD or
 * PALETTE4_MIPMAP_PAD texels of padding count too. at 4 bits, a texture of
 * one texel would keep a whole byte, but describe_surface makes none */
static KMDWORD palette_size(PKMSURFACEDESC surface)
{
    KMDWORD u = surface->u0.USize;
    KMDWORD v = surface->u1.VSize;
    KMDWORD n;
    KMDWORD size = u * v;

    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += 1;
        } else {
            size += u * v;
        }
        if (surface->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP) {
            size += PALETTE4_MIPMAP_PAD;
        } else {
            size += PALETTE8_MIPMAP_PAD;
        }
    }
    if (surface->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP) {
        if (size == 1) {
            size = 1;
        } else {
            size >>= 1;
        }
    }
    return size;
}

/* the bytes of a small VQ texture: its codebook's size for its level, and its
 * indices. the indices are counted as in vq_size, without VQ_8X8_PAD */
static KMDWORD small_vq_size(PKMSURFACEDESC surface)
{
    KMDWORD u;
    KMDWORD v;
    KMDWORD n;
    KMDWORD size;
    int level;

    u = surface->u0.USize >> 1;
    v = surface->u1.VSize >> 1;
    size = u * v;
    level = texture_level(surface->u0.USize, surface->u1.VSize);

    if (surface->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) {
        u >>= 1;
        v >>= 1;
        n = u < v ? u : v;
        while (n > 1) {
            size += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        if (u == v) {
            size += VQ_SMALLEST_BYTES;
        } else {
            size += u * v;
        }
        size += VQ_MIPMAP_PAD;
        size += small_codebook_mipmap_size[level];
    } else {
        size += small_codebook_size[level];
    }
    return size;
}

/* load a 16-bit twiddled texture, width texels on a side, with its mipmaps
 * into the surface at offset. texture's first byte goes MIPMAP16_START bytes
 * into the surface */
static KMINT32 load_mipmap16(KMDWORD offset, PKMDWORD texture, int width)
{
    PKMDWORD source = texture;
    KMDWORD target = offset + MIPMAP16_START;
    int level = texture_level(width, width);

    /* @bug the length counts the MIPMAP16_START bytes the copy skips, which
     * get_mipmap16's doesn't. the copy reads that many bytes past the
     * texture's mipmaps and writes them past the surface's end */
    return kmiCopyToFrameBuffer(target, source,
                                mipmap16_size[level] + MIPMAP16_START);
}

static KMINT32 get_mipmap16(PKMDWORD texture, KMDWORD offset, int width)
{
    KMDWORD source = offset + MIPMAP16_START;
    PKMDWORD target = texture;
    int level = texture_level(width, width);

    return kmiCopyFromFrameBuffer(target, source, mipmap16_size[level]);
}

/* texture holds the codebook and the indices right after it. the codebook goes
 * to the surface at offset, and the indices CODEBOOK_SIZE bytes in */
static KMINT32 load_small_vq(KMDWORD offset, KMBYTE *texture, int width,
                             KMDWORD flags)
{
    KMDWORD target = offset;
    KMDWORD codebook_size;
    KMDWORD indices_size;
    int level = texture_level(width, width);

    if (flags & KM_SURFACEFLAGS_MIPMAPED) {
        codebook_size = small_codebook_mipmap_size[level];
        indices_size = vq_level_end[level] + VQ_MIPMAP_PAD;
    } else {
        codebook_size = small_codebook_size[level];
        indices_size = vq_level_size[level];
    }
    kmiCopyToFrameBuffer(target, (PKMDWORD)texture, codebook_size);
    texture += codebook_size;
    target = target + CODEBOOK_SIZE;
    return kmiCopyToFrameBuffer(target, (PKMDWORD)texture, indices_size);
}

/* the reverse of load_small_vq. texture gets the codebook from the surface at
 * offset, then the indices from CODEBOOK_SIZE bytes in */
static KMINT32 get_small_vq(KMBYTE *texture, KMDWORD offset, int width,
                            KMDWORD flags)
{
    KMBYTE *target = texture;
    KMDWORD codebook_size;
    KMDWORD indices_size;
    int level = texture_level(width, width);

    if (flags & KM_SURFACEFLAGS_MIPMAPED) {
        codebook_size = small_codebook_mipmap_size[level];
        indices_size = vq_level_end[level] + VQ_MIPMAP_PAD;
    } else {
        codebook_size = small_codebook_size[level];
        indices_size = vq_level_size[level];
    }
    kmiCopyFromFrameBuffer((PKMDWORD)target, offset, codebook_size);
    offset += CODEBOOK_SIZE;
    target = target + codebook_size;
    return kmiCopyFromFrameBuffer((PKMDWORD)target, offset, indices_size);
}

/* reload a level of a 4-bit palettized texture from texture. the level is
 * width texels on a side. the levels of 1, 2 and 4 texels share the surface's
 * first 16-byte block. a larger level starts 12 bytes into a block and ends 12
 * bytes into a later one.
 *
 * a block that the level shares is read into buffer, changed there and written
 * back whole. the level's bytes between its first and last block are copied
 * straight to the surface */
static KMSTATUS reload_palette4(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width)
{
    KMDWORD level;
    KMDWORD from;
    KMDWORD to;
    KMBYTE buffer[16];
    KMBYTE *in;
    int i;

    level = texture_level(width, width);
    if (width <= 4) {
        to = (KMDWORD)&buffer[0];
        from = (KMDWORD)surface->pSurface;
        kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
        in = texture;
        if (width == 1) {
            buffer[1] = *in++;
        } else if (width == 2) {
            for (i = 0; i < 2; i++) {
                buffer[2 + i] = *in++;
            }
        } else {
            for (i = 0; i < 8; i++) {
                buffer[4 + i] = *in++;
            }
        }
        from = (KMDWORD)&buffer[0];
        to = (KMDWORD)surface->pSurface;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
    } else {
        to = (KMDWORD)&buffer[0];
        from = (KMDWORD)surface->pSurface;
        from += level4_offset[level] - 12;
        kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
        in = texture;
        for (i = 0; i < 4; i++) {
            buffer[12 + i] = *in++;
        }
        from = (KMDWORD)&buffer[0];
        to = (KMDWORD)surface->pSurface;
        to += level4_offset[level] - 12;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
        if (level4_size[level] - 16 > 0) {
            to = (KMDWORD)surface->pSurface;
            to += level4_offset[level] + 4;
            from = (KMDWORD)texture + 4;
            kmiCopyToFrameBuffer(to, (PKMDWORD)from, level4_size[level] - 16);
        }
        /* @bug for level 10, the last, level4_offset[level + 1] lies past
         * the table's end. in the image the word there is level4_size[0], 1,
         * which puts the last block 11 bytes before the surface */
        to = (KMDWORD)&buffer[0];
        from = (KMDWORD)surface->pSurface;
        from += level4_offset[level + 1] - 12;
        kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
        in = texture + level4_size[level] - 12;
        for (i = 0; i < 12; i++) {
            buffer[i] = *in++;
        }
        from = (KMDWORD)&buffer[0];
        to = (KMDWORD)surface->pSurface;
        to += level4_offset[level + 1] - 12;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
    }
    return KMSTATUS_SUCCESS;
}

/* reload a level of an 8-bit palettized texture from texture. the level is
 * width texels on a side. the levels of 1 and 2 texels lie in the surface's
 * first 8 bytes. those bytes are read into buffer, changed there and written
 * back whole. a larger level is copied straight to its place */
static KMSTATUS reload_palette8(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width)
{
    int level;
    KMDWORD length;
    KMDWORD from;
    KMDWORD to;
    KMBYTE buffer[8];
    KMBYTE *in;
    int i;

    level = texture_level(width, width);
    if (width <= 2) {
        to = (KMDWORD)&buffer[0];
        from = (KMDWORD)surface->pSurface;
        kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
        if (width == 1) {
            in = texture;
            buffer[3] = *in++;
        } else {
            in = texture;
            for (i = 0; i < 4; i++) {
                buffer[4 + i] = *in++;
            }
        }
        from = (KMDWORD)&buffer[0];
        to = (KMDWORD)surface->pSurface;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
    } else {
        length = level8_size[level];
        from = (KMDWORD)texture;
        to = (KMDWORD)surface->pSurface + level8_offset[level];
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, length);
    }
    return KMSTATUS_SUCCESS;
}

/* reload a level of a 16-bit twiddled texture with mipmaps from texture. the
 * level is width texels on a side. the levels of 1 and 2 texels lie in the
 * surface's first 16 bytes. those bytes are read into buffer, changed there
 * and written back whole. a larger level is copied straight to its place */
static KMSTATUS reload_mipmap16(PKMSURFACEDESC surface, KMBYTE *texture,
                                int width)
{
    int level;
    KMDWORD length;
    KMDWORD from;
    KMDWORD to;
    KMBYTE buffer[16];
    KMBYTE *in;
    int i;

    level = texture_level(width, width);
    if (width <= 2) {
        to = (KMDWORD)&buffer[0];
        from = (KMDWORD)surface->pSurface;
        kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
        if (width == 1) {
            in = texture;
            for (i = 0; i < 2; i++) {
                buffer[6 + i] = *in++;
            }
        } else {
            in = texture;
            for (i = 0; i < 8; i++) {
                buffer[8 + i] = *in++;
            }
        }
        from = (KMDWORD)&buffer[0];
        to = (KMDWORD)surface->pSurface;
        kmiPurgeCache((void *)from);
        kmiPurgeCache((void *)(from + CACHE_LINE));
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
    } else {
        length = level16_size[level];
        from = (KMDWORD)texture;
        to = (KMDWORD)surface->pSurface + level16_offset[level];
        kmiCopyToFrameBuffer(to, (PKMDWORD)from, length);
    }
    return KMSTATUS_SUCCESS;
}

/* reload a level's indices of a VQ texture from texture. the level is width
 * texels on a side. a small VQ texture's indices also start at
 * CODEBOOK_SIZE. the level of 1 texel has no 2 by 2 texels, and so no
 * index. nothing is written for it. the levels of 2 and 4 texels share
 * the indices' first 16-byte block. a larger level starts 6 bytes into a
 * block and ends 6 bytes into a later one.
 *
 * a block that the level shares is read into buffer, changed there and written
 * back whole. the level's indices between its first and last block are copied
 * straight to the surface */
static KMSTATUS reload_vq(PKMSURFACEDESC surface, KMBYTE *texture, int width)
{
    int level;
    KMDWORD from;
    KMDWORD to;
    KMBYTE buffer[16];
    KMBYTE *in;
    int i;

    level = texture_level(width, width);
    if (width != 1) {
        if (width <= 4) {
            to = (KMDWORD)&buffer[0];
            from = (KMDWORD)surface->pSurface;
            from += CODEBOOK_SIZE;
            kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
            in = texture;
            if (width == 2) {
                buffer[1] = *in++;
            } else {
                for (i = 0; i < 4; i++) {
                    buffer[2 + i] = *in++;
                }
            }
            from = (KMDWORD)&buffer[0];
            to = (KMDWORD)surface->pSurface;
            to += CODEBOOK_SIZE;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
        } else {
            to = (KMDWORD)&buffer[0];
            from = (KMDWORD)surface->pSurface;
            from += CODEBOOK_SIZE + vq_level_end[level - 1] - 6;
            kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
            in = texture;
            for (i = 0; i < 10; i++) {
                buffer[6 + i] = *in++;
            }
            from = (KMDWORD)&buffer[0];
            to = (KMDWORD)surface->pSurface;
            to += CODEBOOK_SIZE + vq_level_end[level - 1] - 6;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
            if (vq_level_size[level] - 16 > 0) {
                /* @bug kmiCopyToFrameBuffer needs a source on a 4-byte
                 * boundary, as kmiMemCopy4 does. texture + 10 is 2 bytes off
                 * a boundary whenever texture is on one */
                to = (KMDWORD)surface->pSurface;
                to += CODEBOOK_SIZE + vq_level_end[level - 1] + 10;
                from = (KMDWORD)texture + 10;
                kmiCopyToFrameBuffer(to, (PKMDWORD)from,
                                     vq_level_size[level] - 16);
            }
            to = (KMDWORD)&buffer[0];
            from = (KMDWORD)surface->pSurface;
            from += CODEBOOK_SIZE + vq_level_end[level] - 6;
            kmiCopyFromFrameBuffer((PKMDWORD)to, from, sizeof buffer);
            in = texture + vq_level_size[level] - 6;
            for (i = 0; i < 6; i++) {
                buffer[i] = *in++;
            }
            from = (KMDWORD)&buffer[0];
            to = (KMDWORD)surface->pSurface;
            to += CODEBOOK_SIZE + vq_level_end[level] - 6;
            kmiPurgeCache((void *)from);
            kmiPurgeCache((void *)(from + CACHE_LINE));
            kmiCopyToFrameBuffer(to, (PKMDWORD)from, sizeof buffer);
        }
    }
    return KMSTATUS_SUCCESS;
}

/* the 3-bit code whose value is nearest to value, ties going up. a code
 * below 4 stands for 32 times itself. a code from 4 up stands for 31 more than
 * that. its one call, in kmLoadTexture, never runs */
static int nearest_3_bits(KMBYTE value)
{
    int code;

    if (value < 128) {
        code = 3;
    } else {
        code = 4;
    }
    if (value < 112) {
        code = (value + 16) >> 5;
    }
    if (value > 143) {
        code = (value - 15) >> 5;
    }
    return code;
}
