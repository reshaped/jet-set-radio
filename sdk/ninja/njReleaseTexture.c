#include <ninja.h>
#include <sg_xpt.h>

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;
    Sint32 result = 1;

    for (i = 0; i < texlist->nbTexture; i++) {
        if (njReleaseTextureLN(texlist->textures[i].texaddr) < 0) {
            _nj_texerr_.n = i;
            result = -1;
        }
    }
    return result;
}
