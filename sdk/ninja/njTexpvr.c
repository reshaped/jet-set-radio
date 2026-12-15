/* a PVR file's texture header, and the surface made from it. only
 * njTexpvr_jgr.c builds this file, with NJ_TEX_CHECK_FORMAT defined */
#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>

#include "ninja/njpvr.h"

#ifdef NJ_TEX_CHECK_FORMAT
KMSTATUS njCheckTextureFormatLow(NJS_TEXSURFACE *surface, Sint32 width,
                                 Sint32 height, Sint32 type);
#endif

Sint32 _njLoadPvrHeader(Sint32 *width, Sint32 *height, Sint32 *type,
                        Sint32 *size);

/* read the open file's next PVRT chunk header into *size, *type, *width and
 * *height. a chunk of any other name is stepped over by its size. *size is the
 * chunk's bytes after its size word. it returns 1, or -1 where a read fails. it
 * returns -NJD_TEXERR_HEADER for a width or height outside the powers of 2 from
 * 8 to 1024. _nj_texerr_.texerr then holds NJD_TEXERR_HEADER */
Sint32 _njLoadPvrHeader(Sint32 *width, Sint32 *height, Sint32 *type,
                        Sint32 *size)
{
    struct pvrt_header header;
    Uint32 skip;
    Uint32 name;

    do {
        if (njTexFread(&name, CHUNK_WORD_BYTES) < 0) {
            return -1;
        }
        switch (name) {
        case PVRT:
            if (njTexFread(&header, sizeof(header)) < 0) {
                return -1;
            }
            break;
        default:
            if (njTexFread(&skip, CHUNK_WORD_BYTES) < 0) {
                return -1;
            }
            njTexFseek(skip, GDD_SEEK_CUR);
            break;
        }
    } while (name != PVRT);
    *size = header.size;
    *width = header.width;
    switch (*width) {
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
        _nj_texerr_.texerr = NJD_TEXERR_HEADER;
        return -NJD_TEXERR_HEADER;
    }
    *height = header.height;
    switch (*height) {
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
        _nj_texerr_.texerr = NJD_TEXERR_HEADER;
        return -NJD_TEXERR_HEADER;
    }
    *type = header.type;
    return 1;
}

Sint32 njGetSurfacePvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size)
{
    Sint32 width;
    Sint32 height;
    Sint32 type;
    Sint32 result;

    if ((result = _njLoadPvrHeader(&width, &height, &type, size)) < 0) {
        return result;
    }
    if (type == NJD_TEXFMT_ABGR) {
        if (attr & NJD_TEXATTR_AUTOMIPMAP) {
            type = (type & NJD_TEXFMT_COLOR_MASK) | NJD_TEXFMT_ABGR_MM;
        }
    }
#ifdef NJ_TEX_CHECK_FORMAT
    if (njCreateTextureSurface(&info->texsurface, width, height, type) != 0) {
#else
    if (kmCreateTextureSurface((PKMSURFACEDESC)&info->texsurface, width, height,
                               type) != 0) {
#endif
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        return -NJD_TEXERR_SURFACE;
    }
    /* njCreateTextureSurface has put type in Type's top half already, so
     * this OR changes nothing */
    info->texsurface.Type |=
        (((Uint32)type << TEXSURFACE_FORMAT_SHIFT) & TEXSURFACE_FORMAT) |
        (info->texsurface.Type & SURFACE_TYPE_BITS);
    return 1;
}

Sint32 njGetInfoPvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size)
{
    Sint32 width;
    Sint32 height;
    Sint32 type;
    Sint32 result;

    if ((result = _njLoadPvrHeader(&width, &height, &type, size)) < 0) {
        return result;
    }
    if (type == NJD_TEXFMT_ABGR) {
        if (attr & NJD_TEXATTR_AUTOMIPMAP) {
            type = (type & NJD_TEXFMT_COLOR_MASK) | NJD_TEXFMT_ABGR_MM;
        }
    }
#ifdef NJ_TEX_CHECK_FORMAT
    if (njCheckTextureFormatLow(&info->texsurface, width, height, type) != 0) {
#else
    if (njCreateTextureSurface(&info->texsurface, width, height, type) != 1) {
#endif
        _nj_texerr_.texerr = NJD_TEXERR_SURFACE;
        return -NJD_TEXERR_SURFACE;
    }
    return 1;
}
