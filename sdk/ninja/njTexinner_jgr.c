#define NJ_TEXTURE_EXPLICIT_EXTENSION
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

#include "ninja/njpvr.h"

/* the characters of an extension, its dot included */
#define EXTENSION_LENGTH 4

Sint32 njCheckFileName(char *path, char *name, const char *extension)
{
    char ext[EXTENSION_LENGTH + 1];
    Sint32 len;

    len = strlen(name);
    _builtin_strcpy(ext, name + (len - EXTENSION_LENGTH));
    strupr(ext);
    if (ext[0] == '.') {
        /* a name with another extension is taken as one without, and
         * extension is appended to it */
        if (_builtin_strcmp(ext, extension) != 0) {
            goto append;
        }
        _builtin_strcpy(path, _nj_current_texture_path);
        strcat(path, name);
        return 1;
    } else {
    append:
        _builtin_strcpy(path, _nj_current_texture_path);
        strcat(path, name);
        strcat(path, extension);
    }
    return 1;
}

Sint32 njCheckPaletteType(Uint32 type)
{
    switch (type) {
    case NJD_TEXFMT_PALETTIZE4:
    case NJD_TEXFMT_PALETTIZE4_MM:
    case NJD_TEXFMT_PALETTIZE8:
    case NJD_TEXFMT_PALETTIZE8_MM:
        return 1;
    default:
        return 0;
    }
}

Sint32 njCheckFileInfo(Uint32 *globalIndex)
{
    struct gbix_chunk gbix;
    struct {
        Uint32 size;
        Uint32 type;
        Uint16 width;
        Uint16 height;
    } pvrt;
    Uint32 name;
    Uint32 type;

    njTexFseek(0, GDD_SEEK_SET);
    gbix.globalIndex = -1;
    do {
        if (njTexFread(&name, CHUNK_WORD_BYTES) < 0) {
            return -NJD_TEXERR_HEADER;
        }
        switch (name) {
        case GBIX:
            njTexFseek(-CHUNK_WORD_BYTES, GDD_SEEK_CUR);
            if (njTexFread(&gbix, sizeof(gbix)) < 0) {
                return -NJD_TEXERR_HEADER;
            }
            break;
        case PVRT:
            if (njTexFread(&pvrt, sizeof(pvrt)) < 0) {
                return -NJD_TEXERR_HEADER;
            }
            break;
        }
    } while (name != PVRT);
    njTexFseek(0, GDD_SEEK_SET);
    if (gbix.globalIndex != (Uint32)-1) {
        *globalIndex = gbix.globalIndex;
    } else {
        while (njSearchTexList(_nj_texmemlist, _nj_texmemsize,
                               _nj_user_globalIndex) != -1) {
            _nj_user_globalIndex--;
        }
        *globalIndex = _nj_user_globalIndex;
    }
    type = pvrt.type;
    switch (type & NJD_TEXFMT_TYPE_MASK) {
    case NJD_TEXFMT_PALETTIZE4:
    case NJD_TEXFMT_PALETTIZE4_MM:
    case NJD_TEXFMT_PALETTIZE8:
    case NJD_TEXFMT_PALETTIZE8_MM:
        return 1;
    default:
        return 0;
    }
}
