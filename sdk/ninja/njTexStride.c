/* render to texture, stride width and frame buffer BMP capture */
#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

/* a BMP file header as C pads it: 16 bytes, where the file's own takes 14.
 * njFrameBufferBmp writes the file's header a field at a time. of this
 * struct it uses size alone, to hold the pixels' byte count */
struct bmp_file_header {
    Uint16 type;
    Uint32 size;
    Uint16 reserved1;
    Uint16 reserved2;
    Uint32 offset;
};

#define BMP_FILE_HEADER_SIZE 14
#define BMP_INFO_HEADER_SIZE 40
#define BMP_PIXELS (BMP_FILE_HEADER_SIZE + BMP_INFO_HEADER_SIZE)
/* "BM", the file's first two bytes, as a little-endian half-word */
#define BMP_TYPE 0x4d42
/* the file's pixels: one plane, 24 bits to a pixel in 3 bytes */
#define BMP_PLANES 1
#define BMP_BITS 24
#define BMP_BYTES 3
/* the address in the file at bmp of pixel x of row y */
#define PIXEL(bmp, width, x, y)                                                \
    ((bmp) + ((((y) * (width)) + (x)) * BMP_BYTES) + BMP_PIXELS)

void njRenderTextureNum(Uint32 n)
{
    NJS_TEXMEMLIST *texmemlist;

    texmemlist = (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    kmSetPixelClipping(0, 0, texmemlist->texinfo.texsurface.nWidth - 1,
                       texmemlist->texinfo.texsurface.nHeight - 1);
    kmRenderTexture((PKMSURFACEDESC)&texmemlist->texinfo.texsurface);
    kmSetPixelClipping(0, 0, _nj_frame_size_w - 1, _nj_frame_size_h - 1);
}

void njRenderTextureNumG(Uint32 globalIndex)
{
    Sint32 n;

    n = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
    if (n >= 0) {
        kmSetPixelClipping(0, 0,
                           _nj_texmemlist[n].texinfo.texsurface.nWidth - 1,
                           _nj_texmemlist[n].texinfo.texsurface.nHeight - 1);
        kmRenderTexture((PKMSURFACEDESC)&_nj_texmemlist[n].texinfo.texsurface);
        kmSetPixelClipping(0, 0, _nj_frame_size_w - 1, _nj_frame_size_h - 1);
    }
}

void njSetRenderWidth(Uint32 nWidth)
{
    kmSetStrideWidth(nWidth);
}

/* store the value's low 1, 4 or 2 bytes at p, low byte first, for put_b,
 * put_l and put_w. b, l and w are the SH-4's byte, longword and word sizes.
 * each byte is stored alone, so p needs no alignment */
void put_b(Uint32 b, char *p)
{
    p[0] = b;
}

void put_l(Uint32 l, char *p)
{
    p[0] = l;
    p[1] = l >> 8;
    p[2] = l >> 16;
    p[3] = l >> 24;
}

void put_w(Uint32 w, char *p)
{
    p[0] = w;
    p[1] = w >> 8;
}

void njFrameBufferBmp(char *bmp, char *buffer)
{
    struct bmp_file_header header;
    KMISYSTEMMETRICS metrics;
    NJS_TEXSURFACE *surface;
    Sint32 width;
    Sint32 height;
    char *src;
    KMDWORD *texture;
    char *dst;
    Sint32 x;
    Sint32 y;
    Uint32 start;

    kmfGetInternalSystemMetrics(&metrics);
    start = metrics.FBParams.FBStartAddr[0];
    /* @bug the test compares surface 0's TextureSize, a size in bytes, with
     * start, a frame buffer's offset in video memory. a surface's offset is
     * in its pSurface. so surface 1 is read unless the size and the offset
     * happen to be equal */
    if (_nj_framebuffer_surface0_.TextureSize == start) {
        surface = &_nj_framebuffer_surface0_;
    } else {
        surface = &_nj_framebuffer_surface1_;
    }
    width = surface->nWidth;
    height = surface->nHeight;
    src = buffer;
    texture = (KMDWORD *)buffer;
    header.size = width * height * BMP_BYTES;
    kmGetTexture(texture, (PKMSURFACEDESC)surface);
    if (bmp == NULL) {
        return;
    }

    /* the file header: its type, the file's size, 4 reserved bytes and the
     * pixels' offset */
    put_w(BMP_TYPE, bmp);
    /* @bug the file's size takes the pixels' size alone, without the two
     * headers' BMP_PIXELS bytes */
    put_l(header.size, bmp + 2);
    put_l(0, bmp + 6);
    put_l(BMP_PIXELS, bmp + 10);
    /* the info header: its size, the width, the height, the planes and the
     * bits to a pixel. its other six fields are 0 */
    put_l(BMP_INFO_HEADER_SIZE, bmp + 14);
    put_l(width, bmp + 18);
    put_l(height, bmp + 22);
    put_w(BMP_PLANES, bmp + 26);
    put_w(BMP_BITS, bmp + 28);
    put_l(0, bmp + 30);
    put_l(0, bmp + 34);
    put_l(0, bmp + 38);
    put_l(0, bmp + 42);
    put_l(0, bmp + 46);
    put_l(0, bmp + 50);

    switch (_nj_frame_mode_) {
    case NJD_FRAMEBUFFER_MODE_RGB565:
        kmuConvertFBtoBMP((void *)(bmp + BMP_PIXELS), texture, width, height,
                          KM_DSPBPP_RGB565);
        break;
    case NJD_FRAMEBUFFER_MODE_RGB555:
        kmuConvertFBtoBMP((void *)(bmp + BMP_PIXELS), texture, width, height,
                          KM_DSPBPP_RGB555);
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB1555:
        kmuConvertFBtoBMP((void *)(bmp + BMP_PIXELS), texture, width, height,
                          KM_DSPBPP_ARGB1555);
        break;
    case NJD_FRAMEBUFFER_MODE_RGB888:
        /* a BMP of positive height holds its rows from the bottom up. so the
         * frame's first row goes to the file's last */
        for (y = height - 1; y >= 0; y--) {
            for (x = 0; x < width; x++) {
                dst = PIXEL(bmp, width, x, y);
                *dst++ = *src++;
                *dst++ = *src++;
                *dst = *src++;
            }
        }
        break;
    case NJD_FRAMEBUFFER_MODE_ARGB8888:
        for (y = height - 1; y >= 0; y--) {
            for (x = 0; x < width; x++) {
                dst = PIXEL(bmp, width, x, y);
                *dst++ = *src++;
                *dst++ = *src++;
                *dst = *src++;
                src++;
            }
        }
        break;
    }
}
