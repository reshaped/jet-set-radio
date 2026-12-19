/* Ninja texture manager over Shine's 64-bit VRAM allocator and Small-VQ pages.
 */
#if defined(DREAMCAST) || defined(NINJA_DC_HOST_TEST)
#include "ninja_pvr.h"

#include <shinobi.h>
#include <string.h>

/* Little-endian PVR chunk FourCCs & VRAM constants. */
#define PVR_FOURCC_GBIX 0x58494247U
#define PVR_FOURCC_PVRT 0x54525650U
#define PVR_VQ_CODEBOOK 0x800U
#define PVR_MIPMAP16_SKIP 4U
#define PVR_VQ_MIP_PAD 10U
#define PVR_VQ_8X8_PAD 16U
#define PVR_TEXMEM_FREE 0xffffffffU
#define PVR_USER_IDX_MAX 0xffffffefU

/* Texture state globals referenced across game & engine units. */
NJS_TEXLIST *_nj_current_texlist = NULL;
NJS_TEXMEMLIST *_nj_texmemlist = NULL;
bool ninja_texture_bindings_dirty = true;
Uint32 _nj_texmemsize = 0U;
Uint32 _nj_current_texture = PVR_TEXMEM_FREE;
Uint32 _nj_current_texture_bank = PVR_TEXMEM_FREE;
Uint32 _nj_user_globalIndex = PVR_USER_IDX_MAX;
Uint32 _nj_texglobal_color_ = 0U;
Uint32 _nj_tex_max_free_size = 0x00400000U;
Sint32 _nj_tex_count = 0;
NJS_TEXERRSTAT _nj_texerr_;
Sint8 *_nj_texture_buffer_st = NULL;
Uint32 _nj_texture_buffer_max_size = 0U;
char _nj_current_texture_path[256];

/* 16-bit mipmap byte totals (1x1..1024x1024) and Small-VQ codebook/index
 * tables. */
static const uint32_t k_mipmap16_bytes[11] = {
    4U, 12U, 44U, 172U, 684U, 2732U, 10924U, 43692U, 174764U, 699052U, 2796204U,
};
static const uint32_t k_svq_book[7] = {0U, 0U, 0U, 128U, 128U, 256U, 1024U};
static const uint32_t k_svq_book_mm[7] = {0U, 0U, 0U, 128U, 128U, 512U, 2048U};
static const uint32_t k_svq_idx[7] = {1U, 1U, 4U, 16U, 64U, 256U, 1024U};
static const uint32_t k_svq_idx_mm[7] = {1U, 2U, 6U, 22U, 86U, 342U, 1366U};

/* O(1) recent lookup cache for HUD global texture indices. */
enum { RECENT_BUCKETS = 32 };
static uint32_t s_recent[RECENT_BUCKETS];
static uint32_t s_next_free_slot = 0U;

/* 32-byte aligned sector buffer for GD-ROM `.PVR` reads. */
static uint8_t s_gd_sector[GDD_FS_SCTSIZE] __attribute__((aligned(32)));
static GDFS s_gd_file = NULL;
static int32_t s_gd_file_bytes = 0;
static int32_t s_gd_pos = 0;
static int32_t s_gd_cached_sector = -1;

typedef struct {
    uint32_t size;
    uint32_t type;
    uint16_t width;
    uint16_t height;
} PvrtHeader;

static void reset_texerr(void)
{
    _nj_texerr_.n = PVR_TEXMEM_FREE;
    _nj_texerr_.globalIndex = PVR_TEXMEM_FREE;
    _nj_texerr_.texerr = 0U;
    _nj_texerr_.gdstat = 0;
    _nj_texerr_.gderr = 0;
}

static int tex_level(uint32_t w, uint32_t h)
{
    uint32_t side = (w < h) ? w : h;
    switch (side) {
    case 1U:
        return 0;
    case 2U:
        return 1;
    case 4U:
        return 2;
    case 8U:
        return 3;
    case 16U:
        return 4;
    case 32U:
        return 5;
    case 64U:
        return 6;
    case 128U:
        return 7;
    case 256U:
        return 8;
    case 512U:
        return 9;
    case 1024U:
        return 10;
    default:
        return -1;
    }
}

static bool is_palette_category(uint32_t cat)
{
    return cat == NJD_TEXFMT_PALETTIZE4 || cat == NJD_TEXFMT_PALETTIZE4_MM ||
           cat == NJD_TEXFMT_PALETTIZE8 || cat == NJD_TEXFMT_PALETTIZE8_MM;
}

static uint32_t uv_size_code(uint32_t dim)
{
    switch (dim) {
    case 8U:
        return 0U;
    case 16U:
        return 1U;
    case 32U:
        return 2U;
    case 64U:
        return 3U;
    case 128U:
        return 4U;
    case 256U:
        return 5U;
    case 512U:
        return 6U;
    case 1024U:
        return 7U;
    default:
        return dim;
    }
}

static void update_tex_params(NJS_TEXMEMLIST *tex)
{
    ninja_texture_bindings_dirty = true;
    NJS_TEXSURFACE *s = &tex->texinfo.texsurface;
    tex->tspparambuffer = (uv_size_code((uint32_t)s->nWidth) << 3) |
                          (uv_size_code((uint32_t)s->nHeight) & 7U);

    uint32_t tcw =
        ((s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) ? PVR_TCW_MIPMAP : 0U) |
        ((s->fSurfaceFlags & KM_SURFACEFLAGS_VQ) ? PVR_TCW_VQ : 0U) |
        ((uint32_t)s->PixelFormat & PVR_TCW_FMT_MASK) |
        (((uint32_t)(uintptr_t)s->pSurface >> 3) & PVR_TCW_ADDR_MASK);

    if (!(s->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED)) {
        tcw |= PVR_TCW_SCAN_ORDER;
    }
    if (s->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) {
        tcw |= PVR_TCW_STRIDE;
    }

    uint32_t cat = (s->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
    if (cat == NJD_TEXFMT_PALETTIZE4 || cat == NJD_TEXFMT_PALETTIZE4_MM) {
        tcw = (tcw & ~PVR_TCW_PAL_MASK) |
              ((tex->bank & 0x3fU) << PVR_TCW_PAL_SHIFT);
    } else if (cat == NJD_TEXFMT_PALETTIZE8 ||
               cat == NJD_TEXFMT_PALETTIZE8_MM) {
        tcw = (tcw & ~PVR_TCW_PAL_MASK) |
              ((tex->bank & 0x30U) << PVR_TCW_PAL_SHIFT);
    }
    tex->texparambuffer = tcw;
}

static uint32_t compute_surface_bytes(const NJS_TEXSURFACE *s)
{
    uint32_t u = (uint32_t)s->nWidth;
    uint32_t v = (uint32_t)s->nHeight;
    bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;

    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        int lvl = tex_level(u, v);
        if (lvl < 0 || lvl > 6) {
            return 0U;
        }
        return mm ? (k_svq_book_mm[lvl] + k_svq_idx_mm[lvl] + PVR_VQ_MIP_PAD)
                  : (k_svq_book[lvl] + k_svq_idx[lvl]);
    }
    if (s->fSurfaceFlags & KM_SURFACEFLAGS_VQ) {
        u >>= 1;
        v >>= 1;
        uint32_t sz = u * v;
        if (mm) {
            u >>= 1;
            v >>= 1;
            uint32_t n = (u < v) ? u : v;
            while (n > 1U) {
                sz += u * v;
                u >>= 1;
                v >>= 1;
                n >>= 1;
            }
            sz += (u == v) ? 2U : (u * v);
            sz += PVR_VQ_MIP_PAD;
        } else if (s->nWidth == 8 && s->nHeight == 8) {
            sz += PVR_VQ_8X8_PAD;
        }
        return sz + PVR_VQ_CODEBOOK;
    }
    if (s->fSurfaceFlags & KM_SURFACEFLAGS_PALETTIZED) {
        uint32_t sz = u * v;
        if (mm) {
            u >>= 1;
            v >>= 1;
            uint32_t n = (u < v) ? u : v;
            while (n > 1U) {
                sz += u * v;
                u >>= 1;
                v >>= 1;
                n >>= 1;
            }
            sz += (u == v) ? 1U : (u * v);
            sz +=
                (s->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP) ? 43U : 11U;
        }
        if (s->PixelFormat == KM_PIXELFORMAT_PALETTIZED_4BPP && sz > 1U) {
            sz >>= 1;
        }
        return sz;
    }

    uint32_t texels = u * v;
    if (mm) {
        u >>= 1;
        v >>= 1;
        uint32_t n = (u < v) ? u : v;
        while (n > 1U) {
            texels += u * v;
            u >>= 1;
            v >>= 1;
            n >>= 1;
        }
        texels += (u == v) ? 4U : (u * v);
    }
    return texels * 2U;
}

static bool describe_texsurface(NJS_TEXSURFACE *s, int32_t width,
                                int32_t height, uint32_t type)
{
    int lw = tex_level((uint32_t)width, (uint32_t)width);
    int lh = tex_level((uint32_t)height, (uint32_t)height);
    if (lw < 3 || lh < 3) {
        return false;
    }

    uint32_t cat = type & NJD_TEXFMT_TYPE_MASK;
    uint32_t col = type & NJD_TEXFMT_COLOR_MASK;
    bool small_vq = (cat == KM_TEXTURE_SMALLVQ || cat == KM_TEXTURE_SMALLVQ_MM);
    if (small_vq && (width > 64 || height > 64)) {
        return false;
    }

    if (cat != KM_TEXTURE_RECTANGLE && cat != KM_TEXTURE_STRIDE &&
        cat != KM_TEXTURE_TWIDDLED_RECTANGLE && cat != KM_TEXTURE_PALETTIZE4 &&
        cat != KM_TEXTURE_PALETTIZE8 && width != height) {
        return false;
    }

    s->Type =
        (type << TEXSURFACE_FORMAT_SHIFT) |
        (small_vq ? KM_SURFACETYPE_SMALLVQ_TEXTURE : KM_SURFACETYPE_TEXTURE);
    s->BitDepth = KMI_BITDEPTH_16;
    if (cat == KM_TEXTURE_PALETTIZE4 || cat == KM_TEXTURE_PALETTIZE4_MM) {
        s->PixelFormat = KM_PIXELFORMAT_PALETTIZED_4BPP;
    } else if (cat == KM_TEXTURE_PALETTIZE8 ||
               cat == KM_TEXTURE_PALETTIZE8_MM) {
        s->PixelFormat = KM_PIXELFORMAT_PALETTIZED_8BPP;
    } else {
        switch (col) {
        case KM_TEXTURE_ARGB1555:
            s->PixelFormat = KM_PIXELFORMAT_ARGB1555;
            break;
        case KM_TEXTURE_RGB565:
            s->PixelFormat = KM_PIXELFORMAT_RGB565;
            break;
        case KM_TEXTURE_ARGB4444:
            s->PixelFormat = KM_PIXELFORMAT_ARGB4444;
            break;
        case KM_TEXTURE_YUV422:
            s->PixelFormat = KM_PIXELFORMAT_YUV422;
            break;
        case KM_TEXTURE_BUMP:
            s->PixelFormat = KM_PIXELFORMAT_BUMP;
            break;
        default:
            return false;
        }
    }

    s->nWidth = width;
    s->nHeight = height;
    s->fSurfaceFlags = 0U;
    if (cat == KM_TEXTURE_BMP_MM || cat == KM_TEXTURE_TWIDDLED_MM ||
        cat == KM_TEXTURE_VQ_MM || cat == KM_TEXTURE_SMALLVQ_MM ||
        cat == KM_TEXTURE_PALETTIZE4_MM || cat == KM_TEXTURE_PALETTIZE8_MM ||
        cat == 0x1200U) {
        s->fSurfaceFlags |= KM_SURFACEFLAGS_MIPMAPED;
    }

    if (cat == KM_TEXTURE_BMP || cat == KM_TEXTURE_BMP_MM ||
        cat == KM_TEXTURE_TWIDDLED || cat == KM_TEXTURE_TWIDDLED_MM ||
        cat == KM_TEXTURE_TWIDDLED_RECTANGLE || cat == 0x1200U) {
        s->fSurfaceFlags |= KM_SURFACEFLAGS_TWIDDLED;
    }

    if (cat == KM_TEXTURE_VQ || cat == KM_TEXTURE_VQ_MM || small_vq) {
        s->fSurfaceFlags |= KM_SURFACEFLAGS_VQ | KM_SURFACEFLAGS_TWIDDLED;
    }

    if (cat == KM_TEXTURE_STRIDE) {
        s->fSurfaceFlags |= KM_SURFACEFLAGS_STRIDE;
    }

    if (is_palette_category(cat)) {
        s->fSurfaceFlags |=
            KM_SURFACEFLAGS_PALETTIZED | KM_SURFACEFLAGS_TWIDDLED;
    }

    s->TextureSize = (Sint32)compute_surface_bytes(s);
    return s->TextureSize > 0;
}

static bool alloc_texsurface(NJS_TEXSURFACE *s, int32_t width, int32_t height,
                             uint32_t type)
{
    if (!describe_texsurface(s, width, height, type)) {
        return false;
    }

    uint32_t off;
    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;
        off = shine_hw_vram_alloc_small_vq((uint32_t)width, mm);
    } else {
        off = shine_hw_vram_alloc((uint32_t)s->TextureSize);
    }
    if (off == UINT32_MAX) {
        s->pSurface = NULL;
        return false;
    }
    s->pSurface = (Uint32 *)(uintptr_t)off;
    return true;
}

static void free_texsurface(NJS_TEXSURFACE *s)
{
    if (!s || !s->pSurface) {
        return;
    }
    uint32_t off = (uint32_t)(uintptr_t)s->pSurface;
    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;
        shine_hw_vram_free_small_vq(off, (uint32_t)s->nWidth, mm);
    } else {
        shine_hw_vram_free(off);
    }
    s->pSurface = NULL;
}

static uint32_t compute_serialized_bytes(const NJS_TEXSURFACE *s)
{
    if (!s || s->TextureSize <= 0) {
        return 0U;
    }
    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        int lvl = tex_level((uint32_t)s->nWidth, (uint32_t)s->nHeight);
        if (lvl < 0 || lvl > 6) {
            return 0U;
        }
        bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;
        return mm ? (k_svq_book_mm[lvl] + k_svq_idx_mm[lvl] + PVR_VQ_MIP_PAD)
                  : (k_svq_book[lvl] + k_svq_idx[lvl]);
    }
    uint32_t cat = (s->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
    if (cat == KM_TEXTURE_TWIDDLED_MM) {
        int lvl = tex_level((uint32_t)s->nWidth, (uint32_t)s->nHeight);
        return (lvl >= 0) ? k_mipmap16_bytes[lvl] : 0U;
    }
    return (uint32_t)s->TextureSize;
}

static bool upload_small_vq_part(const NJS_TEXSURFACE *s, const uint8_t *data,
                                 uint32_t offset, uint32_t size)
{
    int lvl = tex_level((uint32_t)s->nWidth, (uint32_t)s->nHeight);
    if (lvl < 0 || lvl > 6) {
        return false;
    }
    bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;
    uint32_t book = mm ? k_svq_book_mm[lvl] : k_svq_book[lvl];
    uint32_t idx = mm ? (k_svq_idx_mm[lvl] + PVR_VQ_MIP_PAD) : k_svq_idx[lvl];
    uint32_t total = book + idx;
    if (offset > total || size > total - offset) {
        return false;
    }
    uint32_t base_off = (uint32_t)(uintptr_t)s->pSurface;

    if (offset < book) {
        uint32_t bbytes = book - offset;
        if (bbytes > size) {
            bbytes = size;
        }
        shine_hw_vram_write(base_off + offset, data, bbytes);
        data += bbytes;
        size -= bbytes;
        offset = book;
    }
    if (size > 0U) {
        uint32_t ioff = offset - book;
        shine_hw_vram_write(base_off + PVR_VQ_CODEBOOK + ioff, data, size);
    }
    return true;
}

static bool upload_surface_part(const NJS_TEXSURFACE *s, const void *data,
                                uint32_t offset, uint32_t size)
{
    if (!s || !s->pSurface || !data || !size) {
        return false;
    }
    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        return upload_small_vq_part(s, (const uint8_t *)data, offset, size);
    }
    uint32_t ser = compute_serialized_bytes(s);
    if (ser == 0U || offset > ser || size > ser - offset) {
        return false;
    }
    uint32_t cat = (s->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
    uint32_t skip = (cat == KM_TEXTURE_TWIDDLED_MM) ? PVR_MIPMAP16_SKIP : 0U;
    shine_hw_vram_write((uint32_t)(uintptr_t)s->pSurface + skip + offset, data,
                        size);
    return true;
}

static bool upload_surface_all(const NJS_TEXSURFACE *s, const void *data)
{
    if (!s || !s->pSurface || !data) {
        return false;
    }
    uint32_t ser = compute_serialized_bytes(s);
    if (ser == 0U) {
        return false;
    }
    return upload_surface_part(s, data, 0U, ser);
}

static bool readback_surface_all(const NJS_TEXSURFACE *s, void *dst)
{
    if (!s || !s->pSurface || !dst) {
        return false;
    }
    uint32_t base = (uint32_t)(uintptr_t)s->pSurface;
    if ((s->Type & SURFACE_TYPE_BITS) == KM_SURFACETYPE_SMALLVQ_TEXTURE) {
        int lvl = tex_level((uint32_t)s->nWidth, (uint32_t)s->nHeight);
        if (lvl < 0 || lvl > 6) {
            return false;
        }
        bool mm = (s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) != 0U;
        uint32_t book = mm ? k_svq_book_mm[lvl] : k_svq_book[lvl];
        uint32_t idx =
            mm ? (k_svq_idx_mm[lvl] + PVR_VQ_MIP_PAD) : k_svq_idx[lvl];
        shine_hw_vram_read(dst, base, book);
        shine_hw_vram_read((uint8_t *)dst + book, base + PVR_VQ_CODEBOOK, idx);
        return true;
    }
    uint32_t cat = (s->Type >> TEXSURFACE_FORMAT_SHIFT) & NJD_TEXFMT_TYPE_MASK;
    if (cat == KM_TEXTURE_TWIDDLED_MM) {
        int lvl = tex_level((uint32_t)s->nWidth, (uint32_t)s->nHeight);
        if (lvl < 0) {
            return false;
        }
        shine_hw_vram_read(dst, base + PVR_MIPMAP16_SKIP,
                           k_mipmap16_bytes[lvl]);
        return true;
    }
    shine_hw_vram_read(dst, base, (uint32_t)s->TextureSize);
    return true;
}

/* Parse optional in-memory GBIX / PVRT header ahead of pixel data. */
static const void *parse_memory_pvr(PvrtHeader *out_hdr, uint32_t *out_gbix,
                                    const void *data)
{
    *out_gbix = PVR_TEXMEM_FREE;
    if (!data) {
        return NULL;
    }

    const uint8_t *cur = (const uint8_t *)data;
    for (int depth = 0; depth < 4; ++depth) {
        uint32_t tag = 0U;
        __builtin_memcpy(&tag, cur, 4U);
        cur += 4U;
        if (tag == PVR_FOURCC_GBIX) {
            uint32_t sz = 0U;
            __builtin_memcpy(&sz, cur, 4U);
            cur += 4U;
            if (sz < 4U || sz > 0x00100000U || (sz & 3U) != 0U) {
                return NULL;
            }
            __builtin_memcpy(out_gbix, cur, 4U);
            cur += sz;
        } else if (tag == PVR_FOURCC_PVRT) {
            __builtin_memcpy(&out_hdr->size, cur, 4U);
            __builtin_memcpy(&out_hdr->type, cur + 4U, 8U);
            return cur + 12U;
        } else {
            return NULL;
        }
    }
    return NULL;
}

/* GD-ROM buffered `.PVR` reader. */
static int gd_open_pvr(const char *path)
{
    s_gd_file = gdFsOpen(path, NULL);
    if (!s_gd_file) {
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return -2;
    }
    Sint32 fsize = 0;
    if (!gdFsGetFileSize(s_gd_file, &fsize) || fsize < 0) {
        gdFsClose(s_gd_file);
        s_gd_file = NULL;
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return -2;
    }
    s_gd_file_bytes = fsize;
    s_gd_pos = 0;
    s_gd_cached_sector = -1;
    return 0;
}

static void gd_close_pvr(void)
{
    if (s_gd_file) {
        gdFsClose(s_gd_file);
        s_gd_file = NULL;
    }
}

static bool gd_skip_bytes(uint32_t bytes)
{
    if (!s_gd_file || s_gd_pos < 0 || s_gd_file_bytes < 0 ||
        s_gd_pos > s_gd_file_bytes ||
        bytes > (uint32_t)(s_gd_file_bytes - s_gd_pos)) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return false;
    }
    s_gd_pos += (int32_t)bytes;
    return true;
}

static bool gd_read_bytes(void *dst, uint32_t bytes)
{
    if (!s_gd_file || !dst || !bytes || s_gd_pos < 0 || s_gd_file_bytes < 0 ||
        s_gd_pos > s_gd_file_bytes ||
        bytes > (uint32_t)(s_gd_file_bytes - s_gd_pos)) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return false;
    }

    uint8_t *out = (uint8_t *)dst;
    uint32_t rem = bytes;
    while (rem > 0U) {
        int32_t sec = s_gd_pos >> 11;
        int32_t in_sec = s_gd_pos & (GDD_FS_SCTSIZE - 1);

        /* Direct multi-sector burst when destination is 32-byte aligned! */
        if (in_sec == 0 && rem >= GDD_FS_SCTSIZE &&
            (((uintptr_t)out & 31U) == 0U)) {
            int32_t nsec = (int32_t)(rem >> 11);
            if (gdFsSeek(s_gd_file, sec, GDD_SEEK_SET) != 0 ||
                gdFsRead(s_gd_file, nsec, out) != 0) {
                _nj_texerr_.gdstat = gdFsGetStat(s_gd_file);
                _nj_texerr_.gderr = gdFsGetErrStat(s_gd_file);
                _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
                return false;
            }
            uint32_t chunk = (uint32_t)nsec << 11;
            out += chunk;
            s_gd_pos += (int32_t)chunk;
            rem -= chunk;
            continue;
        }

        if (s_gd_cached_sector != sec) {
            if (gdFsSeek(s_gd_file, sec, GDD_SEEK_SET) != 0 ||
                gdFsRead(s_gd_file, 1, s_gd_sector) != 0) {
                _nj_texerr_.gdstat = gdFsGetStat(s_gd_file);
                _nj_texerr_.gderr = gdFsGetErrStat(s_gd_file);
                _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
                return false;
            }
            s_gd_cached_sector = sec;
        }
        uint32_t avail = (uint32_t)(GDD_FS_SCTSIZE - in_sec);
        uint32_t take = (rem < avail) ? rem : avail;
        __builtin_memcpy(out, s_gd_sector + in_sec, take);
        out += take;
        s_gd_pos += (int32_t)take;
        rem -= take;
    }
    return true;
}

static bool gd_stream_to_surface(const NJS_TEXSURFACE *s, uint32_t payload)
{
    if (!s || !s_gd_file || payload == 0U || s_gd_pos < 0 ||
        s_gd_file_bytes < 0 || s_gd_pos > s_gd_file_bytes ||
        payload > (uint32_t)(s_gd_file_bytes - s_gd_pos)) {
        _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
        return false;
    }
    if (_nj_texture_buffer_st &&
        _nj_texture_buffer_max_size >= GDD_FS_SCTSIZE) {
        uint8_t *buf = (uint8_t *)_nj_texture_buffer_st;
        uint32_t buf_cap = _nj_texture_buffer_max_size;
        uint32_t off = 0U;
        while (off < payload) {
            uint32_t part = payload - off;
            if (part > buf_cap) {
                part = buf_cap;
            }
            if (!gd_read_bytes(buf, part) ||
                !upload_surface_part(s, buf, off, part)) {
                return false;
            }
            off += part;
        }
        return true;
    }

    /* Stream sector-by-sector directly from the intact sector cache without
     * aliasing s_gd_sector as both cache and destination buffer. */
    uint32_t off = 0U;
    while (off < payload) {
        int32_t sec = s_gd_pos >> 11;
        int32_t in_sec = s_gd_pos & (GDD_FS_SCTSIZE - 1);
        if (s_gd_cached_sector != sec) {
            if (gdFsSeek(s_gd_file, sec, GDD_SEEK_SET) != 0 ||
                gdFsRead(s_gd_file, 1, s_gd_sector) != 0) {
                _nj_texerr_.gdstat = gdFsGetStat(s_gd_file);
                _nj_texerr_.gderr = gdFsGetErrStat(s_gd_file);
                _nj_texerr_.texerr = NJD_TEXERR_FILELOAD;
                return false;
            }
            s_gd_cached_sector = sec;
        }
        uint32_t avail = (uint32_t)(GDD_FS_SCTSIZE - in_sec);
        uint32_t rem = payload - off;
        uint32_t take = (rem < avail) ? rem : avail;
        if (!upload_surface_part(s, s_gd_sector + in_sec, off, take)) {
            return false;
        }
        s_gd_pos += (int32_t)take;
        off += take;
    }
    return true;
}

static bool build_pvr_path(char *out_path, size_t cap, const char *name)
{
    if (!out_path || !name || cap == 0U) {
        return false;
    }
    size_t plen = strlen(_nj_current_texture_path);
    size_t nlen = strlen(name);

    bool has_pvr = false;
    if (nlen >= 4U && name[nlen - 4U] == '.') {
        char c1 = name[nlen - 3U];
        char c2 = name[nlen - 2U];
        char c3 = name[nlen - 1U];
        if ((c1 == 'P' || c1 == 'p') && (c2 == 'V' || c2 == 'v') &&
            (c3 == 'R' || c3 == 'r')) {
            has_pvr = true;
        }
    }
    size_t ext_len = has_pvr ? 0U : 4U;
    if (plen >= cap || nlen > cap - 1U - plen ||
        ext_len > cap - 1U - plen - nlen) {
        return false;
    }
    __builtin_memcpy(out_path, _nj_current_texture_path, plen);
    __builtin_memcpy(out_path + plen, name, nlen);
    if (ext_len > 0U) {
        __builtin_memcpy(out_path + plen + nlen, ".PVR", 5U);
    } else {
        out_path[plen + nlen] = '\0';
    }
    return true;
}

static bool gd_read_pvr_headers(PvrtHeader *out_hdr, uint32_t *out_gbix)
{
    s_gd_pos = 0;
    *out_gbix = PVR_TEXMEM_FREE;
    for (;;) {
        uint32_t tag = 0U;
        if (!gd_read_bytes(&tag, 4U)) {
            return false;
        }
        if (tag == PVR_FOURCC_GBIX) {
            uint32_t sz = 0U;
            if (!gd_read_bytes(&sz, 4U) || sz < 4U) {
                return false;
            }
            if (!gd_read_bytes(out_gbix, 4U)) {
                return false;
            }
            if (sz > 4U && !gd_skip_bytes(sz - 4U)) {
                return false;
            }
        } else if (tag == PVR_FOURCC_PVRT) {
            return gd_read_bytes(out_hdr, sizeof(*out_hdr));
        } else {
            uint32_t skip = 0U;
            if (!gd_read_bytes(&skip, 4U) || !gd_skip_bytes(skip)) {
                return false;
            }
        }
    }
}

/* `_nj_texmemlist` management. */
static int search_texlist(uint32_t global_idx)
{
    if (!_nj_texmemlist || global_idx == PVR_TEXMEM_FREE) {
        return -1;
    }
    uint32_t b = global_idx & (RECENT_BUCKETS - 1U);
    uint32_t hit = s_recent[b];
    if (hit < _nj_texmemsize && _nj_texmemlist[hit].globalIndex == global_idx) {
        return (int)hit;
    }
    for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
        if (_nj_texmemlist[i].globalIndex == global_idx) {
            s_recent[b] = i;
            return (int)i;
        }
    }
    return -1;
}

static int search_texlist_bank(uint32_t global_idx, uint32_t bank)
{
    if (!_nj_texmemlist) {
        return -1;
    }
    for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
        if (_nj_texmemlist[i].globalIndex == global_idx &&
            _nj_texmemlist[i].bank == bank) {
            return (int)i;
        }
    }
    return -1;
}

static uint32_t next_auto_global_index(void)
{
    if (_nj_user_globalIndex > PVR_USER_IDX_MAX) {
        _nj_user_globalIndex = PVR_USER_IDX_MAX;
    }
    while (search_texlist(_nj_user_globalIndex) >= 0) {
        _nj_user_globalIndex = (_nj_user_globalIndex == 0U)
                                   ? PVR_USER_IDX_MAX
                                   : (_nj_user_globalIndex - 1U);
    }
    return _nj_user_globalIndex;
}

static NJS_TEXMEMLIST *insert_texmem_entry(Uint32 *handle,
                                           const NJS_TEXINFO *info,
                                           uint32_t global_idx, uint32_t flags,
                                           uint32_t bank)
{
    if (!_nj_texmemlist || global_idx == PVR_TEXMEM_FREE) {
        return NULL;
    }
    uint32_t slot = _nj_texmemsize;
    if (s_next_free_slot < _nj_texmemsize &&
        _nj_texmemlist[s_next_free_slot].globalIndex == PVR_TEXMEM_FREE) {
        slot = s_next_free_slot;
    } else {
        for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
            if (_nj_texmemlist[i].globalIndex == PVR_TEXMEM_FREE) {
                slot = i;
                break;
            }
        }
    }
    if (slot >= _nj_texmemsize) {
        return NULL;
    }
    s_next_free_slot = (slot + 1U < _nj_texmemsize) ? (slot + 1U) : 0U;

    NJS_TEXMEMLIST *rec = &_nj_texmemlist[slot];
    rec->globalIndex = global_idx;
    rec->bank = bank;
    rec->tspparambuffer = 0U;
    rec->texparambuffer = 0U;
    rec->texaddr = flags & ~TEXMEM_SURFACE_OWNER;
    rec->texinfo = *info;
    rec->count = (flags & TEXMEM_LOADED) ? 1U : 0U;
    rec->dummy = 0U;
    if (flags & TEXMEM_LOADED) {
        update_tex_params(rec);
    }

    s_recent[global_idx & (RECENT_BUCKETS - 1U)] = _nj_texmemsize;
    if ((uint32_t)_nj_tex_count <= slot) {
        _nj_tex_count = (Sint32)(slot + 1U);
    }
    *handle = (Uint32)(uintptr_t)rec;
    return rec;
}

static void clear_texmem_entry(NJS_TEXMEMLIST *rec)
{
    ninja_texture_bindings_dirty = true;
    __builtin_memset(rec, 0, sizeof(*rec));
    rec->globalIndex = PVR_TEXMEM_FREE;
    rec->bank = PVR_TEXMEM_FREE;
    while (_nj_tex_count > 0 &&
           _nj_texmemlist[_nj_tex_count - 1].globalIndex == PVR_TEXMEM_FREE) {
        _nj_tex_count--;
    }
    for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
        if (_nj_texmemlist[i].globalIndex == PVR_TEXMEM_FREE) {
            s_next_free_slot = i;
            break;
        }
    }
}

void njInitTextureBuffer(Sint8 *addr, Uint32 size)
{
    _nj_texture_buffer_st = addr;
    _nj_texture_buffer_max_size = (size >> 11) << 11;
}

void njInitTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    ninja_texture_bindings_dirty = true;
    if (_nj_texmemlist && _nj_texmemsize > 0U) {
        njReleaseTextureAll();
    }
    _nj_current_texlist = NULL;
    _nj_texmemlist = addr;
    _nj_texmemsize = n;
    for (uint32_t i = 0; i < RECENT_BUCKETS; ++i) {
        s_recent[i] = n;
    }
    for (uint32_t i = 0; i < n; ++i) {
        __builtin_memset(&addr[i], 0, sizeof(addr[i]));
        addr[i].globalIndex = PVR_TEXMEM_FREE;
        addr[i].bank = PVR_TEXMEM_FREE;
    }
    s_next_free_slot = 0U;
    _nj_tex_count = 0;
    _nj_current_texture_path[0] = '\0';
    _nj_current_texture = PVR_TEXMEM_FREE;
    _nj_current_texture_bank = PVR_TEXMEM_FREE;
    reset_texerr();
}

void njExitTexture(void)
{
    njReleaseTextureAll();
}

void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type, Sint32 width,
                      Sint32 height)
{
    info->texaddr = tex;
    info->texsurface.nWidth = width;
    info->texsurface.nHeight = height;
    info->texsurface.Type = (Uint32)type << TEXSURFACE_FORMAT_SHIFT;
}

void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex,
                      Uint32 attr)
{
    ninja_texture_bindings_dirty = true;
    texname->filename = addr;
    texname->attr = attr;
    texname->texaddr = globalIndex;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    if (!texlist) {
        return -1;
    }
    _nj_current_texlist = texlist;
    return 1;
}

static void bind_texmem_to_context(const NJS_TEXMEMLIST *tex)
{
    _nj_current_texture = tex->globalIndex;
    _nj_current_texture_bank = tex->bank;
    _nj_current_ctx_->TSPPARAMBUFFER =
        (_nj_current_ctx_->TSPPARAMBUFFER & ~PVR_TSP_UV_MASK) |
        (tex->tspparambuffer & PVR_TSP_UV_MASK);
    _nj_current_ctx_->TexturePARAMBUFFER = tex->texparambuffer;
    _nj_texglobal_color_ =
        tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
}

Sint32 njSetTextureNum(Uint32 n)
{
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture) {
        return -1;
    }
    const NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    if (!tex) {
        return -1;
    }
    if (tex->globalIndex != _nj_current_texture ||
        tex->bank != _nj_current_texture_bank ||
        _nj_current_ctx_->TexturePARAMBUFFER != tex->texparambuffer ||
        (_nj_current_ctx_->TSPPARAMBUFFER & PVR_TSP_UV_MASK) !=
            (tex->tspparambuffer & PVR_TSP_UV_MASK)) {
        bind_texmem_to_context(tex);
    }
    return 1;
}

Sint32 njSetTextureNumG(Uint32 globalIndex)
{
    int idx = search_texlist(globalIndex);
    if (idx < 0) {
        return -1;
    }
    const NJS_TEXMEMLIST *tex = &_nj_texmemlist[idx];
    if (globalIndex != _nj_current_texture ||
        tex->bank != _nj_current_texture_bank ||
        _nj_current_ctx_->TexturePARAMBUFFER != tex->texparambuffer ||
        (_nj_current_ctx_->TSPPARAMBUFFER & PVR_TSP_UV_MASK) !=
            (tex->tspparambuffer & PVR_TSP_UV_MASK)) {
        bind_texmem_to_context(tex);
    }
    return 1;
}

Uint32 njGetTextureNumG(void)
{
    return _nj_current_texture;
}

static Sint32 acquire_texcontinue(NJS_TEXLIST *texlist, Uint32 n)
{
    NJS_TEXNAME *tn = &texlist->textures[n];
    Uint32 *handle = &tn->texaddr;
    NJS_TEXMEMLIST *prev =
        ninja_texmem_from_handle(texlist->textures[n - 1U].texaddr);
    if (!prev || !(prev->texaddr & TEXMEM_LOADED) ||
        prev->globalIndex == PVR_TEXMEM_FREE) {
        return -1;
    }
    uint32_t cat = (prev->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
                   NJD_TEXFMT_TYPE_MASK;
    if (!is_palette_category(cat)) {
        *handle = (Uint32)(uintptr_t)prev;
        prev->count++;
        return 1;
    }
    uint32_t bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
    int same_bank = search_texlist_bank(prev->globalIndex, bank);
    if (same_bank >= 0) {
        *handle = (Uint32)(uintptr_t)&_nj_texmemlist[same_bank];
    } else {
        NJS_TEXMEMLIST *rec = insert_texmem_entry(
            handle, &prev->texinfo, prev->globalIndex, TEXMEM_LOADED, bank);
        if (!rec) {
            return -1;
        }
        rec->count = prev->count;
    }
    for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
        if (_nj_texmemlist[i].globalIndex == prev->globalIndex) {
            _nj_texmemlist[i].count++;
        }
    }
    return 1;
}

static Sint32 load_single_memory_tex(NJS_TEXLIST *texlist, Uint32 n)
{
    NJS_TEXNAME *tn = &texlist->textures[n];
    Uint32 *handle = &tn->texaddr;

    if ((tn->attr & NJD_TEXATTR_TEXCONTINUE) && n > 0U) {
        return acquire_texcontinue(texlist, n);
    }

    NJS_TEXINFO *src_info = (NJS_TEXINFO *)tn->filename;
    if (!src_info) {
        return -1;
    }
    NJS_TEXINFO local_info = *src_info;
    PvrtHeader pvrt = {0};
    uint32_t hdr_gbix = PVR_TEXMEM_FREE;
    const void *pixels = parse_memory_pvr(&pvrt, &hdr_gbix, local_info.texaddr);
    if (pixels) {
        local_info.texaddr = (void *)(uintptr_t)pixels;
        local_info.texsurface.nWidth = pvrt.width;
        local_info.texsurface.nHeight = pvrt.height;
        local_info.texsurface.Type = pvrt.type << TEXSURFACE_FORMAT_SHIFT;
        /* Update caller's NJS_TEXINFO just like retail njLoadMemoryTexture. */
        *src_info = local_info;
    }

    uint32_t type = local_info.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    bool pal = is_palette_category(type & NJD_TEXFMT_TYPE_MASK);
    uint32_t bank = PVR_TEXMEM_FREE;
    uint32_t global_idx = PVR_TEXMEM_FREE;

    if (tn->attr & NJD_TEXATTR_GLOBALINDEX) {
        global_idx = tn->texaddr;
    } else if (tn->attr & NJD_TEXATTR_PALGLOBALINDEX) {
        global_idx = tn->texaddr & NJD_TEXPALGLOBAL_MASK;
        bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        pal = true;
    } else {
        global_idx =
            (hdr_gbix != PVR_TEXMEM_FREE) ? hdr_gbix : next_auto_global_index();
        if (pal) {
            bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        }
    }
    if (global_idx == PVR_TEXMEM_FREE) {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        _nj_texerr_.n = n;
        return -1;
    }

    int existing = search_texlist(global_idx);
    if (existing >= 0) {
        NJS_TEXMEMLIST *base = &_nj_texmemlist[existing];
        if (pal) {
            int same_bank = search_texlist_bank(global_idx, bank);
            if (same_bank >= 0) {
                *handle = (Uint32)(uintptr_t)&_nj_texmemlist[same_bank];
                for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
                    if (_nj_texmemlist[i].globalIndex == global_idx) {
                        _nj_texmemlist[i].count++;
                    }
                }
                return 1;
            }
            if (base->texaddr & TEXMEM_LOADED) {
                NJS_TEXMEMLIST *rec = insert_texmem_entry(
                    handle, &base->texinfo, global_idx, TEXMEM_LOADED, bank);
                if (!rec) {
                    return -1;
                }
                rec->count = base->count;
                for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
                    if (_nj_texmemlist[i].globalIndex == global_idx) {
                        _nj_texmemlist[i].count++;
                    }
                }
                return 1;
            }
        } else if (base->texaddr & TEXMEM_LOADED) {
            *handle = (Uint32)(uintptr_t)base;
            base->count++;
            return 1;
        }
    }

    if (!alloc_texsurface(&local_info.texsurface, local_info.texsurface.nWidth,
                          local_info.texsurface.nHeight, type)) {
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        _nj_texerr_.n = n;
        _nj_texerr_.globalIndex = global_idx;
        return -1;
    }
    if (!upload_surface_all(&local_info.texsurface, local_info.texaddr)) {
        free_texsurface(&local_info.texsurface);
        _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
        _nj_texerr_.n = n;
        _nj_texerr_.globalIndex = global_idx;
        return -1;
    }

    if (existing >= 0 && !(_nj_texmemlist[existing].texaddr & TEXMEM_LOADED)) {
        NJS_TEXMEMLIST *base = &_nj_texmemlist[existing];
        base->texinfo = local_info;
        base->texaddr |= TEXMEM_LOADED | (pal ? TEXMEM_SURFACE_OWNER : 0U);
        base->count = 1U;
        update_tex_params(base);
        *handle = (Uint32)(uintptr_t)base;
        return 1;
    }

    NJS_TEXMEMLIST *rec = insert_texmem_entry(handle, &local_info, global_idx,
                                              TEXMEM_LOADED, bank);
    if (!rec) {
        free_texsurface(&local_info.texsurface);
        return -1;
    }
    if (pal) {
        rec->texaddr |= TEXMEM_SURFACE_OWNER;
    }
    return 1;
}

static Sint32 load_single_file_tex(NJS_TEXLIST *texlist, Uint32 n)
{
    NJS_TEXNAME *tn = &texlist->textures[n];
    Uint32 *handle = &tn->texaddr;

    if ((tn->attr & NJD_TEXATTR_TEXCONTINUE) && n > 0U) {
        return acquire_texcontinue(texlist, n);
    }

    char path[320];
    if (!build_pvr_path(path, sizeof(path), (const char *)tn->filename)) {
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return -1;
    }
    if (gd_open_pvr(path) < 0) {
        return -1;
    }

    PvrtHeader pvrt = {0};
    uint32_t file_gbix = PVR_TEXMEM_FREE;
    if (!gd_read_pvr_headers(&pvrt, &file_gbix)) {
        gd_close_pvr();
        _nj_texerr_.texerr = NJD_TEXERR_HEADER;
        return -1;
    }

    uint32_t type = pvrt.type;
    if (type == NJD_TEXFMT_ABGR && (tn->attr & NJD_TEXATTR_AUTOMIPMAP)) {
        type = (type & NJD_TEXFMT_COLOR_MASK) | NJD_TEXFMT_ABGR_MM;
    }

    bool pal = is_palette_category(type & NJD_TEXFMT_TYPE_MASK);
    uint32_t bank = PVR_TEXMEM_FREE;
    uint32_t global_idx = PVR_TEXMEM_FREE;

    if (tn->attr & NJD_TEXATTR_GLOBALINDEX) {
        global_idx = tn->texaddr;
    } else if (tn->attr & NJD_TEXATTR_PALGLOBALINDEX) {
        global_idx = tn->texaddr & NJD_TEXPALGLOBAL_MASK;
        bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        pal = true;
    } else {
        global_idx = (file_gbix != PVR_TEXMEM_FREE) ? file_gbix
                                                    : next_auto_global_index();
        if (pal) {
            bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        }
    }
    if (global_idx == PVR_TEXMEM_FREE) {
        gd_close_pvr();
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }

    int existing = search_texlist(global_idx);
    if (existing >= 0) {
        NJS_TEXMEMLIST *base = &_nj_texmemlist[existing];
        if (base->texaddr & TEXMEM_LOADED) {
            gd_close_pvr();
            if (pal) {
                int same_bank = search_texlist_bank(global_idx, bank);
                if (same_bank >= 0) {
                    *handle = (Uint32)(uintptr_t)&_nj_texmemlist[same_bank];
                } else {
                    NJS_TEXMEMLIST *rec =
                        insert_texmem_entry(handle, &base->texinfo, global_idx,
                                            TEXMEM_LOADED, bank);
                    if (!rec) {
                        return -1;
                    }
                    rec->count = base->count;
                }
                for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
                    if (_nj_texmemlist[i].globalIndex == global_idx) {
                        _nj_texmemlist[i].count++;
                    }
                }
                return 1;
            }
            *handle = (Uint32)(uintptr_t)base;
            base->count++;
            return 1;
        }
    }

    NJS_TEXINFO info;
    __builtin_memset(&info, 0, sizeof(info));
    if (!alloc_texsurface(&info.texsurface, pvrt.width, pvrt.height, type)) {
        gd_close_pvr();
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        return -1;
    }

    uint32_t ser_bytes = compute_serialized_bytes(&info.texsurface);
    uint32_t payload = (pvrt.size > 8U) ? (pvrt.size - 8U) : 0U;
    if (payload > ser_bytes) {
        payload = ser_bytes;
    }
    if (payload == 0U || !gd_stream_to_surface(&info.texsurface, payload)) {
        free_texsurface(&info.texsurface);
        gd_close_pvr();
        return -1;
    }
    gd_close_pvr();

    NJS_TEXMEMLIST *rec =
        insert_texmem_entry(handle, &info, global_idx, TEXMEM_LOADED, bank);
    if (!rec) {
        free_texsurface(&info.texsurface);
        return -1;
    }
    if (pal) {
        rec->texaddr |= TEXMEM_SURFACE_OWNER;
    }
    return 1;
}

static Sint32 load_tex_entry(NJS_TEXLIST *texlist, Uint32 n)
{
    /* Even a cache hit can redirect the name to another live record. */
    ninja_texture_bindings_dirty = true;
    if (!texlist || n >= texlist->nbTexture) {
        return -1;
    }
    if (texlist->textures[n].attr & NJD_TEXATTR_TYPE_MEMORY) {
        return load_single_memory_tex(texlist, n);
    }
    return load_single_file_tex(texlist, n);
}

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    reset_texerr();
    if (!texlist || texlist->nbTexture == 0U) {
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    for (Uint32 i = 0; i < texlist->nbTexture; ++i) {
        if (load_tex_entry(texlist, i) < 0) {
            _nj_texerr_.n = i;
            return -1;
        }
    }
    return 1;
}

Sint32 njLoadTextureNum(Uint32 n)
{
    reset_texerr();
    return load_tex_entry(_nj_current_texlist, n);
}

static Sint32 reload_texmem_record(NJS_TEXMEMLIST *tex, Uint32 n, void *data,
                                   Uint32 attr, Uint32 lod)
{
    if (!tex || !(tex->texaddr & TEXMEM_LOADED)) {
        _nj_texerr_.n = n;
        return -1;
    }

    if (attr & NJD_TEXATTR_TYPE_MEMORY) {
        const NJS_TEXSURFACE *s = &tex->texinfo.texsurface;
        if ((s->fSurfaceFlags & KM_SURFACEFLAGS_MIPMAPED) && lod != 0U) {
            if (s->fSurfaceFlags &
                (KM_SURFACEFLAGS_VQ | KM_SURFACEFLAGS_PALETTIZED)) {
                _nj_texerr_.n = n;
                return -1;
            }
            int lvl = tex_level(lod, lod);
            if (lvl < 0 || lod > (uint32_t)s->nWidth ||
                lod > (uint32_t)s->nHeight) {
                _nj_texerr_.n = n;
                return -1;
            }
            uint32_t start = lvl ? k_mipmap16_bytes[lvl - 1] : 0U;
            uint32_t sz = k_mipmap16_bytes[lvl] - start;
            if (!upload_surface_part(s, data, start, sz)) {
                _nj_texerr_.n = n;
                return -1;
            }
            return 1;
        }
        if (!upload_surface_all(s, data)) {
            _nj_texerr_.n = n;
            return -1;
        }
        return 1;
    }

    char path[320];
    if (!build_pvr_path(path, sizeof(path), (const char *)data)) {
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return -1;
    }
    if (gd_open_pvr(path) < 0) {
        _nj_texerr_.n = n;
        return -1;
    }
    PvrtHeader pvrt = {0};
    uint32_t gbix = PVR_TEXMEM_FREE;
    if (!gd_read_pvr_headers(&pvrt, &gbix)) {
        gd_close_pvr();
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_HEADER;
        return -1;
    }
    const NJS_TEXSURFACE *s = &tex->texinfo.texsurface;
    uint32_t ser_bytes = compute_serialized_bytes(s);
    uint32_t payload = (pvrt.size > 8U) ? (pvrt.size - 8U) : 0U;
    if (payload > ser_bytes) {
        payload = ser_bytes;
    }
    if ((uint32_t)pvrt.width != s->nWidth ||
        (uint32_t)pvrt.height != s->nHeight || payload == 0U ||
        !gd_stream_to_surface(s, payload)) {
        gd_close_pvr();
        _nj_texerr_.n = n;
        return -1;
    }
    gd_close_pvr();
    return 1;
}

Sint32 njReLoadTextureNum(Uint32 n, void *data, Uint32 attr, Uint32 lod)
{
    reset_texerr();
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture) {
        return -1;
    }
    NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    return reload_texmem_record(tex, n, data, attr, lod);
}

Sint32 njReLoadTextureNumG(Uint32 globalIndex, void *data, Uint32 attr,
                           Uint32 lod)
{
    reset_texerr();
    int idx = search_texlist(globalIndex);
    if (idx < 0) {
        _nj_texerr_.globalIndex = globalIndex;
        return -1;
    }
    Sint32 res = reload_texmem_record(&_nj_texmemlist[idx], PVR_TEXMEM_FREE,
                                      data, attr, lod);
    if (res < 0) {
        _nj_texerr_.globalIndex = globalIndex;
    }
    return res;
}

static bool upload_rect_16bpp(const NJS_TEXSURFACE *s, const void *src_pixels,
                              uint32_t src_bytes, uint32_t w, uint32_t h,
                              uint32_t dst_x, uint32_t dst_y, uint32_t src_x,
                              uint32_t src_y, uint32_t src_u)
{
    if (!s || !s->pSurface || !src_pixels || w == 0U || h == 0U ||
        s->nWidth == 0U || s->nHeight == 0U) {
        return false;
    }
    if (s->fSurfaceFlags &
        (KM_SURFACEFLAGS_TWIDDLED | KM_SURFACEFLAGS_MIPMAPED |
         KM_SURFACEFLAGS_VQ | KM_SURFACEFLAGS_PALETTIZED)) {
        return false;
    }
    uint32_t sw = (uint32_t)s->nWidth;
    uint32_t sh = (uint32_t)s->nHeight;
    if (dst_x >= sw || w > sw - dst_x || dst_y >= sh || h > sh - dst_y) {
        return false;
    }
    if (src_u != 0U) {
        if (src_u > 4096U || src_x >= src_u || w > src_u - src_x ||
            src_y > 4096U) {
            return false;
        }
    }

    uint32_t dst_pitch = sw * 2U;
    uint32_t row_bytes = w * 2U;
    uint32_t src_pitch = (src_u == 0U) ? row_bytes : (src_u * 2U);
    if (src_bytes != 0U) {
        uint64_t end_off = (src_u == 0U)
                               ? ((uint64_t)h * row_bytes)
                               : ((uint64_t)(src_y + h - 1U) * src_pitch +
                                  (uint64_t)(src_x + w) * 2U);
        if (end_off > (uint64_t)src_bytes) {
            return false;
        }
    }

    uint32_t dst_off =
        (uint32_t)(uintptr_t)s->pSurface + dst_y * dst_pitch + dst_x * 2U;
    const uint8_t *src =
        (const uint8_t *)src_pixels +
        ((src_u == 0U) ? 0U : (src_y * src_pitch + src_x * 2U));

    for (uint32_t y = 0; y < h; ++y) {
        shine_hw_vram_write(dst_off, src, row_bytes);
        dst_off += dst_pitch;
        src += src_pitch;
    }
    return true;
}

Sint32 njReLoadRectangleTexturePartNum(Uint32 n, void *texaddr, Uint32 attr,
                                       Uint32 *p)
{
    reset_texerr();
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture || !p ||
        p[0] == 0U || p[0] > 1024U || p[1] == 0U || p[1] > 1024U) {
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
        return -1;
    }
    NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    if (!tex) {
        _nj_texerr_.n = n;
        return -1;
    }

    if (attr & NJD_TEXATTR_TYPE_MEMORY) {
        if (!upload_rect_16bpp(&tex->texinfo.texsurface, texaddr, 0U, p[0],
                               p[1], p[2], p[3], p[4], p[5], p[6])) {
            _nj_texerr_.n = n;
            _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
            return -1;
        }
        return 1;
    }

    char path[320];
    if (!build_pvr_path(path, sizeof(path), (const char *)texaddr)) {
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_FILEOPEN;
        return -1;
    }
    if (gd_open_pvr(path) < 0) {
        _nj_texerr_.n = n;
        return -1;
    }
    PvrtHeader pvrt = {0};
    uint32_t gbix = PVR_TEXMEM_FREE;
    if (!gd_read_pvr_headers(&pvrt, &gbix)) {
        gd_close_pvr();
        _nj_texerr_.n = n;
        return -1;
    }
    uint32_t len = (pvrt.size > 8U) ? (pvrt.size - 8U) : 0U;
    if (!_nj_texture_buffer_st || len == 0U ||
        len > _nj_texture_buffer_max_size ||
        !gd_read_bytes(_nj_texture_buffer_st, len)) {
        gd_close_pvr();
        _nj_texerr_.n = n;
        return -1;
    }
    gd_close_pvr();
    if (!upload_rect_16bpp(&tex->texinfo.texsurface, _nj_texture_buffer_st, len,
                           p[0], p[1], p[2], p[3], p[4], p[5], p[6])) {
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_TEXMEMLOAD;
        return -1;
    }
    return 1;
}

Sint32 njReadTextureNum(Uint32 n, void *dest)
{
    reset_texerr();
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture) {
        _nj_texerr_.n = n;
        return -1;
    }
    const NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    if (!tex || !readback_surface_all(&tex->texinfo.texsurface, dest)) {
        _nj_texerr_.n = n;
        return -1;
    }
    return 1;
}

Sint32 njReadTextureNumG(Uint32 globalIndex, void *dest)
{
    reset_texerr();
    int idx = search_texlist(globalIndex);
    if (idx < 0 ||
        !readback_surface_all(&_nj_texmemlist[idx].texinfo.texsurface, dest)) {
        _nj_texerr_.globalIndex = globalIndex;
        return -1;
    }
    return 1;
}

static Sint32 release_texmem_record(NJS_TEXMEMLIST *tex)
{
    ninja_texture_bindings_dirty = true;
    if (!tex) {
        return -1;
    }
    if (tex->texaddr & TEXMEM_LOADED) {
        uint32_t cat =
            (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
            NJD_TEXFMT_TYPE_MASK;
        if (!is_palette_category(cat)) {
            if (tex->count > 0U) {
                tex->count--;
            }
            if (tex->count == 0U) {
                free_texsurface(&tex->texinfo.texsurface);
                if (_nj_current_texture == tex->globalIndex) {
                    _nj_current_texture = PVR_TEXMEM_FREE;
                }
                clear_texmem_entry(tex);
            }
        } else {
            uint32_t g = tex->globalIndex;
            if (tex->count > 1U) {
                for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
                    if (_nj_texmemlist[i].globalIndex == g) {
                        _nj_texmemlist[i].count--;
                    }
                }
            } else {
                free_texsurface(&tex->texinfo.texsurface);
                if (_nj_current_texture == g) {
                    _nj_current_texture = PVR_TEXMEM_FREE;
                }
                for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
                    if (_nj_texmemlist[i].globalIndex == g) {
                        clear_texmem_entry(&_nj_texmemlist[i]);
                    }
                }
            }
        }
        return 1;
    }
    if (tex->globalIndex != PVR_TEXMEM_FREE) {
        clear_texmem_entry(tex);
        return 1;
    }
    _nj_texerr_.texerr = NJD_TEXERR_OTHER;
    return -1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    if (!texlist) {
        return -1;
    }
    Sint32 res = 1;
    for (Uint32 i = 0; i < texlist->nbTexture; ++i) {
        NJS_TEXMEMLIST *rec =
            ninja_texmem_from_handle(texlist->textures[i].texaddr);
        if (release_texmem_record(rec) < 0) {
            _nj_texerr_.n = i;
            res = -1;
        }
    }
    return res;
}

Sint32 njReleaseTextureNum(Uint32 n)
{
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture) {
        return -1;
    }
    NJS_TEXMEMLIST *rec =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    Sint32 res = release_texmem_record(rec);
    if (res < 0) {
        _nj_texerr_.n = n;
    }
    return res;
}

void njReleaseTextureAll(void)
{
    if (_nj_texmemlist) {
        for (uint32_t i = 0; i < _nj_texmemsize; ++i) {
            NJS_TEXMEMLIST *tex = &_nj_texmemlist[i];
            if (tex->texaddr & TEXMEM_LOADED) {
                uint32_t cat =
                    (tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT) &
                    NJD_TEXFMT_TYPE_MASK;
                free_texsurface(&tex->texinfo.texsurface);
                if (is_palette_category(cat)) {
                    uint32_t g = tex->globalIndex;
                    for (uint32_t j = 0; j < _nj_texmemsize; ++j) {
                        if (_nj_texmemlist[j].globalIndex == g) {
                            clear_texmem_entry(&_nj_texmemlist[j]);
                        }
                    }
                } else {
                    clear_texmem_entry(tex);
                }
            } else if (tex->globalIndex != PVR_TEXMEM_FREE) {
                clear_texmem_entry(tex);
            }
        }
    }
    _nj_current_texture = PVR_TEXMEM_FREE;
    _nj_current_texture_bank = PVR_TEXMEM_FREE;
}

typedef struct {
    NJS_TEXMEMLIST *addr;
    uint32_t count;
} CompactCtx;

static void on_vram_relocated(uint32_t old_off, uint32_t new_off, void *user)
{
    CompactCtx *ctx = (CompactCtx *)user;
    for (uint32_t i = 0; i < ctx->count; ++i) {
        NJS_TEXMEMLIST *t = &ctx->addr[i];
        if (t->globalIndex != PVR_TEXMEM_FREE && (t->texaddr & TEXMEM_LOADED) &&
            (uint32_t)(uintptr_t)t->texinfo.texsurface.pSurface == old_off) {
            t->texinfo.texsurface.pSurface = (Uint32 *)(uintptr_t)new_off;
        }
    }
}

void njGarbageTexture(NJS_TEXMEMLIST *addr, Uint32 n)
{
    NJS_TEXMEMLIST *table =
        (_nj_texmemlist && _nj_texmemsize > 0U) ? _nj_texmemlist : addr;
    uint32_t count =
        (_nj_texmemlist && _nj_texmemsize > 0U) ? _nj_texmemsize : n;
    if (!table || !count) {
        return;
    }
    const NJS_TEXMEMLIST *active = NULL;
    if (_nj_current_texture != PVR_TEXMEM_FREE) {
        for (uint32_t i = 0; i < count; ++i) {
            if (table[i].globalIndex == _nj_current_texture &&
                table[i].bank == _nj_current_texture_bank &&
                (table[i].texaddr & TEXMEM_LOADED)) {
                active = &table[i];
                break;
            }
        }
    }
    CompactCtx ctx = {table, count};
    shine_hw_vram_compact(on_vram_relocated, &ctx);
    for (uint32_t i = 0; i < count; ++i) {
        if (table[i].globalIndex != PVR_TEXMEM_FREE &&
            (table[i].texaddr & TEXMEM_LOADED)) {
            update_tex_params(&table[i]);
        }
    }
    if (active) {
        bind_texmem_to_context(active);
    } else {
        _nj_current_texture = PVR_TEXMEM_FREE;
        _nj_current_texture_bank = PVR_TEXMEM_FREE;
    }
}

Uint32 njCalcTexture(Uint32 flag)
{
    if (flag == NJD_TEXMEM_MAXSIZE) {
        return _nj_tex_max_free_size;
    }
    uint32_t free_bytes = 0U, max_block = 0U;
    shine_hw_vram_stats(&free_bytes, &max_block, NULL);
    return (flag == NJD_TEXMEM_FREESIZE) ? free_bytes : max_block;
}

void njRenderTextureNum(Uint32 n)
{
    if (!_nj_current_texlist || n >= _nj_current_texlist->nbTexture) {
        return;
    }
    const NJS_TEXMEMLIST *tex =
        ninja_texmem_from_handle(_nj_current_texlist->textures[n].texaddr);
    if (!tex || !(tex->texaddr & TEXMEM_LOADED)) {
        return;
    }
    const NJS_TEXSURFACE *s = &tex->texinfo.texsurface;
    if (s->fSurfaceFlags & KM_SURFACEFLAGS_TWIDDLED) {
        return;
    }

    ShineHwTexFormat fmt;
    switch (s->PixelFormat & PVR_TCW_FMT_MASK) {
    case KM_PIXELFORMAT_ARGB1555:
        fmt = SHINE_HW_TEX_ARGB1555;
        break;
    case KM_PIXELFORMAT_RGB565:
        fmt = SHINE_HW_TEX_RGB565;
        break;
    case KM_PIXELFORMAT_ARGB4444:
        fmt = SHINE_HW_TEX_ARGB4444;
        break;
    default:
        return;
    }

    ninja_ensure_ta_ready();
    ninja_push_cursors();
    if (!shine_hw_render_to_texture(
            (uint32_t)(uintptr_t)s->pSurface, (uint32_t)s->nWidth,
            (uint32_t)s->nHeight, fmt,
            (s->fSurfaceFlags & KM_SURFACEFLAGS_STRIDE) != 0U)) {
        _nj_texerr_.n = n;
        _nj_texerr_.texerr = NJD_TEXERR_OTHER;
    }
    scene_wall_clear();
    ninja_pull_cursors();
}
#else
typedef int ninja_tex_host_unused;
#endif
