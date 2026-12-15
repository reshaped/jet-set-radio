#include <ninja.h>
#include <sg_xpt.h>

void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type, Sint32 width,
                      Sint32 height)
{
    info->texaddr = tex;
    info->texsurface.nWidth = width;
    info->texsurface.nHeight = height;
    info->texsurface.Type = type << TEXSURFACE_FORMAT_SHIFT;
}

void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex,
                      Uint32 attr)
{
    /* both arms store addr: under NJD_TEXATTR_TYPE_MEMORY it is the texture's
     * NJS_TEXINFO, and otherwise its file's name */
    if (attr & NJD_TEXATTR_TYPE_MEMORY) {
        texname->filename = addr;
    } else {
        texname->filename = addr;
    }
    texname->attr = attr;
    texname->texaddr = globalIndex;
}
