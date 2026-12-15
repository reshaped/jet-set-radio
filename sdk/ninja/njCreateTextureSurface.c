#include <kamui.h>
#include <ninja.h>

KMSTATUS njCheckTextureFormatLow(NJS_TEXSURFACE *surface, Sint32 width,
                                 Sint32 height, Sint32 type);

Sint32 njCreateTextureSurface(NJS_TEXSURFACE *surface, Sint32 width,
                              Sint32 height, Sint32 type)
{
    KMSTATUS status;
    Sint32 h;
    Sint32 w;

    w = width;
    h = height;
    status = njCheckTextureFormatLow(surface, w, h, type);
    if (status == KMSTATUS_SUCCESS) {
        if ((surface->Type & SURFACE_TYPE_BITS) ==
            KM_SURFACETYPE_SMALLVQ_TEXTURE) {
            status = kmiVQalloc((PKMSURFACEDESC)surface);
        } else {
            status = kmiTXalloc(surface->TextureSize, (PKMSURFACEDESC)surface);
        }
        if (status == KMSTATUS_NOT_ENOUGH_MEMORY) {
            kmiDefaultInterruptHandler(KMSTATUS_NOT_ENOUGH_MEMORY);
        }
    }
    return status;
}
