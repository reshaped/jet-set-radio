/* njLoadTextureLN and its two loaders: one for a texture's file, one for a
 * texture in memory. after a load, a texture name's texaddr holds the address
 * of its record, an NJS_TEXMEMLIST in _nj_texmemlist. a palettized texture
 * has a record for each palette bank it is loaded in. those records share one
 * global index, one cache copy and one surface in video memory.
 * njSetFlagAddrAllTexture and njAddTextureCount change the flags and user
 * counts of every record of a global index at once.
 *
 * a load that makes a record, or that loads texels for a listed one, sets the
 * record's dummy. the dummy is 0 after a success, or else the failure's
 * NJD_TEXERR_ code. the exception is a failed njCheckFileInfo, which stores its
 * code in _nj_texerr_.texerr alone. the record it makes keeps the dummy its
 * slot held */
#define NJ_TEXTURE_EXPLICIT_EXTENSION
#include <ninja.h>
#include <sg_xpt.h>
#include "ninja/njtexmem.h"
#include "ninja/njtexload_jgr.h"

/* the bank of a record that belongs to no palette bank */
#define NO_BANK (-1)

/* neither bit of NJD_TEXATTR_READAREA_MASK: the texels go to video memory
 * alone */
#define READAREA_VIDEO 0

/* the global index njLoadPvrHeader gives a PVR file with no GBIX chunk */
#define NO_GLOBALINDEX ((Uint32)0xffffffff)

Sint32 njLoadFileTexture(NJS_TEXLIST *texlist, Uint32 n);
Sint32 njLoadMemoryTexture(NJS_TEXLIST *texlist, Uint32 n);
Sint32 (*_njloadtexture[])(NJS_TEXLIST *texlist, Uint32 n) = {
    njLoadFileTexture,
    njLoadMemoryTexture,
};

Sint32 njLoadTextureLN(NJS_TEXLIST *texlist, Uint32 n)
{
    Int source;

    source = 0;
    if (texlist->textures[n].attr & NJD_TEXATTR_TYPE_MEMORY) {
        source = 1;
    }
    return _njloadtexture[source](texlist, n);
}

/* njLoadTextureLN for a texture in a file. a texture may share its global
 * index with a record that isn't in video memory. its load to video memory
 * then reads the record's texinfo.texaddr, not the file. it does so whether
 * or not the record holds a cache copy */
Sint32 njLoadFileTexture(NJS_TEXLIST *texlist, Uint32 n)
{
    Uint32 *handle;
    NJS_TEXMEMLIST *other;
    NJS_TEXNAME *texname;
    NJS_TEXNAME *previous;
    Sint32 result;
    char path[256];
    Sint32 index;
    Sint32 bank_index;
    Sint32 palettized;
    Uint32 globalIndex;
    Uint32 bank;
    Sint32 listing;
    /* no statement names these two words. they give the stack frame the
     * original's layout */
    Uint32 unused[2];
    NJS_TEXINFO error_info;
    NJS_TEXINFO *load_info;

    palettized = 0;
    bank = NO_BANK;
    texname = &texlist->textures[n];
    handle = &texname->texaddr;
    if (texname->attr & NJD_TEXATTR_TEXCONTINUE) {
        if (n > 0) {
            previous = &texlist->textures[n - 1];
#if defined(JGR_SELECTOR) && !defined(NONMATCHING)
            /* @bug the European selector, built with JGR_SELECTOR, takes the
             * previous name's texaddr field itself as the record. the four
             * game programs take the record at the address the field holds */
            other = (NJS_TEXMEMLIST *)&previous->texaddr;
#else
            other = (NJS_TEXMEMLIST *)previous->texaddr;
#endif
            bank = (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
            /* @bug in the original, globalIndex is unset on this path, and
             * njEntryTexMemList stores it as the new record's global index */
#ifdef NONMATCHING
            globalIndex = other->globalIndex;
#endif
#if defined(JGR_SELECTOR) && !defined(NONMATCHING)
            /* @bug the selector searches the records for the unset globalIndex,
             * then tests TEXMEM_CACHED in the record at the index found.
             * njSearchTexList returns -1 where it finds none, and the test then
             * reads before the start of _nj_texmemlist */
            index =
                njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (_nj_texmemlist[index].texaddr & TEXMEM_CACHED) {
#else
            if (other->texaddr & TEXMEM_CACHED) {
#endif
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_CACHED | TEXMEM_LOADED, bank);
            } else {
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_LOADED, bank);
            }
            RECORD(handle)->dummy = 0;
            njSetTextureParam(RECORD(handle));
#if defined(JGR_SELECTOR) && !defined(NONMATCHING)
            /* nothing reads this store. it is here because the original
             * selector makes it */
            palettized = 1;
#endif
            return 1;
        }
    }

    njCheckFileName(path, texname->filename, ".PVR");
    if (texlist->textures[n].attr & NJD_TEXATTR_GLOBALINDEX) {
        globalIndex = texlist->textures[n].texaddr;
        if ((index = njSearchTexList(_nj_texmemlist, _nj_texmemsize,
                                     globalIndex)) < 0) {
            listing = UNLISTED;
        } else {
            listing = LISTED;
        }
        if ((result = njTexFopen(path)) < 0) {
            njMemCopy(&error_info.texsurface, &_nj_tex_err_surface,
                      sizeof(NJS_TEXSURFACE));
            njEntryTexMemList(handle, &error_info, globalIndex, 0, NO_BANK);
            RECORD(handle)->dummy = -result;
            RECORD(handle)->count = 0;
            return -1;
        }
    } else if (texlist->textures[n].attr & NJD_TEXATTR_PALGLOBALINDEX) {
        globalIndex = texname->texaddr & NJD_TEXPALGLOBAL_MASK;
        bank = (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        if ((index = njSearchTexList(_nj_texmemlist, _nj_texmemsize,
                                     globalIndex)) < 0) {
            listing = UNLISTED;
        } else if ((bank_index =
                        njSearchTexList3(_nj_texmemlist, _nj_texmemsize,
                                         globalIndex, bank)) < 0) {
            listing = OTHER_BANK;
        } else {
            listing = LISTED;
        }
        palettized = 1;
        if ((result = njTexFopen(path)) < 0) {
            njMemCopy(&error_info.texsurface, &_nj_tex_err_surface,
                      sizeof(NJS_TEXSURFACE));
            njEntryTexMemList(handle, &error_info, globalIndex, 0, bank);
            RECORD(handle)->dummy = -result;
            RECORD(handle)->count = 0;
            return -1;
        }
    } else {
        /* @bug globalIndex is unset here, and only a successful
         * njCheckFileInfo stores one. a failed open or a failed
         * njCheckFileInfo makes a record with the unset global index */
        if ((result = njTexFopen(path)) < 0) {
            njMemCopy(&error_info.texsurface, &_nj_tex_err_surface,
                      sizeof(NJS_TEXSURFACE));
            njEntryTexMemList(handle, &error_info, globalIndex, 0, NO_BANK);
            RECORD(handle)->dummy = -result;
            RECORD(handle)->count = 0;
            return -1;
        }
        if ((palettized = njCheckFileInfo(&globalIndex)) < 0) {
            njMemCopy(&error_info.texsurface, &_nj_tex_err_surface,
                      sizeof(NJS_TEXSURFACE));
            njEntryTexMemList(handle, &error_info, globalIndex, 0, NO_BANK);
            _nj_texerr_.texerr = -palettized;
            njTexFclose();
            return -1;
        }
        index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        if (palettized == 1) {
            bank = (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
            if (index < 0) {
                listing = UNLISTED;
            } else {
                bank_index = njSearchTexList3(_nj_texmemlist, _nj_texmemsize,
                                              globalIndex, bank);
                if (bank_index < 0) {
                    listing = OTHER_BANK;
                } else {
                    listing = LISTED;
                }
            }
        } else {
            if (index < 0) {
                listing = UNLISTED;
            } else {
                listing = LISTED;
            }
        }
    }

    switch (listing) {
    case OTHER_BANK:
        other = &_nj_texmemlist[index];
        if (other->texaddr & TEXMEM_LOADED) {
            switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
            case READAREA_VIDEO:
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  other->texaddr, bank);
                RECORD(handle)->count = other->count;
                RECORD(handle)->dummy = 0;
                njAddTextureCount(globalIndex);
                break;
            case NJD_TEXATTR_CACHE:
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromFile(texname,
                                                      &other->texinfo)) < 0) {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = -result;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = 0;
                        njSetFlagAddrAllTexture(
                            globalIndex, TEXMEM_CACHED,
                            RECORD(handle)->texinfo.texaddr);
                    }
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED | TEXMEM_LOADED, bank);
                    RECORD(handle)->count = other->count;
                    RECORD(handle)->dummy = 0;
                }
                break;
            case NJD_TEXATTR_BOTH:
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromFile(texname,
                                                      &other->texinfo)) < 0) {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = -result;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = 0;
                        njSetFlagAddrAllTexture(
                            globalIndex, TEXMEM_CACHED | TEXMEM_LOADED,
                            RECORD(handle)->texinfo.texaddr);
                    }
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED | TEXMEM_LOADED, bank);
                    RECORD(handle)->count = other->count;
                    RECORD(handle)->dummy = 0;
                    njAddTextureCount(globalIndex);
                }
                break;
            }
        } else {
            switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
            case READAREA_VIDEO:
            case NJD_TEXATTR_BOTH:
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED, bank);
                    RECORD(handle)->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED, bank);
                    RECORD(handle)->dummy = 0;
                    njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                            RECORD(handle)->texinfo.texaddr);
                    other->texaddr |= TEXMEM_SURFACE_OWNER;
                }
                break;
            case NJD_TEXATTR_CACHE:
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_CACHED, bank);
                RECORD(handle)->dummy = 0;
                break;
            }
        }
        njTexFclose();
        break;

    case LISTED:
        /* @bug index is the global index's first record, in whatever palette
         * bank. a palettized name takes it over bank_index, its own bank's
         * record. so where that record comes later, the name takes another
         * bank's */
        other = &_nj_texmemlist[index];
        texname->texaddr = (Uint32)other;
        switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
        case READAREA_VIDEO:
            if (other->texaddr & TEXMEM_LOADED) {
                if (palettized) {
                    njAddTextureCount(globalIndex);
                } else {
                    other->count++;
                }
            } else {
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                                other->texinfo.texaddr);
                        other->texaddr |= TEXMEM_SURFACE_OWNER;
                    } else {
                        njSetTextureParam(other);
                        other->texaddr |= TEXMEM_LOADED;
                        other->count++;
                    }
                }
            }
            break;
        case NJD_TEXATTR_CACHE:
            if (!(other->texaddr & TEXMEM_CACHED)) {
                if ((result = njLoadCacheFromFile(texname, &other->texinfo)) <
                    0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_CACHED,
                                                other->texinfo.texaddr);
                    } else {
                        other->texaddr |= TEXMEM_CACHED;
                    }
                }
            }
            break;
        case NJD_TEXATTR_BOTH:
            if (other->texaddr & TEXMEM_LOADED) {
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromFile(texname,
                                                      &other->texinfo)) < 0) {
                        other->dummy = -result;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        other->dummy = 0;
                        if (palettized) {
                            njSetFlagAddrAllTexture(
                                globalIndex, TEXMEM_CACHED | TEXMEM_LOADED,
                                other->texinfo.texaddr);
                        } else {
                            other->texaddr |= TEXMEM_CACHED;
                            other->count++;
                        }
                    }
                } else {
                    if (palettized) {
                        njAddTextureCount(globalIndex);
                    } else {
                        other->count++;
                    }
                }
            } else {
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                                other->texinfo.texaddr);
                        other->texaddr |= TEXMEM_SURFACE_OWNER;
                    } else {
                        njSetTextureParam(other);
                        other->texaddr |= TEXMEM_LOADED;
                        other->count = 1;
                    }
                }
            }
            break;
        }
        goto close_file;

    case UNLISTED:
        load_info = njTexMemList(globalIndex);
        switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
        case READAREA_VIDEO:
            if ((result = njLoadTexMemFromFile(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                RECORD(handle)->count = 0;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                njTexFclose();
                return -1;
            } else {
                njEntryTexMemList(handle, load_info, globalIndex, TEXMEM_LOADED,
                                  bank);
                RECORD(handle)->dummy = 0;
                if (palettized) {
                    RECORD(handle)->texaddr |= TEXMEM_SURFACE_OWNER;
                }
            }
            break;
        case NJD_TEXATTR_CACHE:
            if ((result = njLoadCacheFromFile(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                njTexFclose();
                return -1;
            } else {
                njEntryTexMemList(handle, load_info, globalIndex, TEXMEM_CACHED,
                                  bank);
                RECORD(handle)->dummy = 0;
            }
            break;
        case NJD_TEXATTR_BOTH:
            if ((result = njLoadCacheFromFile(texname, load_info)) < 0) {
                /* @bug error_info is unset on this path, and the record
                 * copies its texture info from it. this switch's other
                 * failures pass load_info */
                njEntryTexMemList(handle, &error_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                RECORD(handle)->count = 0;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                njTexFclose();
                return -1;
            }
            if ((result = njLoadTexMemFromMemory(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, TEXMEM_CACHED,
                                  bank);
                RECORD(handle)->dummy = -result;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                njTexFclose();
                return -1;
            }
            njEntryTexMemList(handle, load_info, globalIndex,
                              TEXMEM_CACHED | TEXMEM_LOADED, bank);
            RECORD(handle)->dummy = 0;
            if (palettized) {
                RECORD(handle)->texaddr |= TEXMEM_SURFACE_OWNER;
            }
            break;
        }
    close_file:
        njTexFclose();
        break;
    }
    return 1;
}

Sint32 njLoadMemoryTexture(NJS_TEXLIST *texlist, Uint32 n)
{
    Uint32 *handle;
    NJS_TEXNAME *texname;
    NJS_TEXNAME *previous;
    NJS_TEXINFO *info;
    Uint32 *data;
    NJS_PVRHEADERDATA pvrt;
    Uint32 file_index;
    NJS_TEXINFO *load_info;
    Sint32 result;
    Sint32 index;
    Sint32 bank_index;
    Sint32 palettized;
    Uint32 globalIndex;
    Uint32 bank;
    Sint32 listing;
    NJS_TEXMEMLIST *other;

    bank = NO_BANK;
    texname = &texlist->textures[n];
    handle = &texname->texaddr;
    if (texname->attr & NJD_TEXATTR_TEXCONTINUE) {
        if (n > 0) {
            previous = &texlist->textures[n - 1];
#if defined(JGR_SELECTOR) && !defined(NONMATCHING)
            /* @bug the European selector, built with JGR_SELECTOR, takes the
             * previous name's texaddr field itself as the record. the four
             * game programs take the record at the address the field holds */
            other = (NJS_TEXMEMLIST *)&previous->texaddr;
#else
            other = (NJS_TEXMEMLIST *)previous->texaddr;
#endif
            bank = (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
            /* @bug in the original, globalIndex is unset on this path, and
             * njEntryTexMemList stores it as the new record's global index */
#ifdef NONMATCHING
            globalIndex = other->globalIndex;
#endif
#if defined(JGR_SELECTOR) && !defined(NONMATCHING)
            /* @bug the selector searches the records for the unset globalIndex,
             * then tests TEXMEM_CACHED in the record at the index found.
             * njSearchTexList returns -1 where it finds none, and the test then
             * reads before the start of _nj_texmemlist */
            index =
                njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (_nj_texmemlist[index].texaddr & TEXMEM_CACHED) {
#else
            if (other->texaddr & TEXMEM_CACHED) {
#endif
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_CACHED | TEXMEM_LOADED, bank);
            } else {
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_LOADED, bank);
            }
            RECORD(handle)->dummy = 0;
            njSetTextureParam(RECORD(handle));
            return 1;
        }
    }

    if (texname->attr & NJD_TEXATTR_GLOBALINDEX) {
        globalIndex = texname->texaddr;
        info = (NJS_TEXINFO *)texname->filename;
        data = njLoadPvrHeader(&pvrt, &file_index, info->texaddr);
        if (data) {
            info->texaddr = data;
            info->texsurface.nWidth = pvrt.nWidth;
            info->texsurface.nHeight = pvrt.nHeight;
            info->texsurface.Type = pvrt.nTextureType
                                    << TEXSURFACE_FORMAT_SHIFT;
        }
        index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        if (index < 0) {
            listing = UNLISTED;
        } else {
            listing = LISTED;
        }
        palettized = 0;
    } else if (texlist->textures[n].attr & NJD_TEXATTR_PALGLOBALINDEX) {
        globalIndex = texname->texaddr & NJD_TEXPALGLOBAL_MASK;
        bank = (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        index = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        info = (NJS_TEXINFO *)texname->filename;
        data = njLoadPvrHeader(&pvrt, &file_index, info->texaddr);
        if (data) {
            info->texaddr = data;
            info->texsurface.nWidth = pvrt.nWidth;
            info->texsurface.nHeight = pvrt.nHeight;
            info->texsurface.Type = pvrt.nTextureType
                                    << TEXSURFACE_FORMAT_SHIFT;
        }
        if (index < 0) {
            listing = UNLISTED;
        } else {
            bank_index = njSearchTexList3(_nj_texmemlist, _nj_texmemsize,
                                          globalIndex, bank);
            if (bank_index < 0) {
                listing = OTHER_BANK;
            } else {
                listing = LISTED;
            }
        }
        palettized = 1;
    } else {
        info = (NJS_TEXINFO *)texname->filename;
        data = njLoadPvrHeader(&pvrt, &globalIndex, info->texaddr);
        if (data) {
            info->texaddr = data;
            info->texsurface.nWidth = pvrt.nWidth;
            info->texsurface.nHeight = pvrt.nHeight;
            info->texsurface.Type = pvrt.nTextureType
                                    << TEXSURFACE_FORMAT_SHIFT;
        }
        if (globalIndex == NO_GLOBALINDEX) {
            while ((index = njSearchTexList(_nj_texmemlist, _nj_texmemsize,
                                            _nj_user_globalIndex)) != -1) {
                _nj_user_globalIndex--;
            }
            globalIndex = _nj_user_globalIndex;
            palettized =
                njCheckPaletteType(pvrt.nTextureType & NJD_TEXFMT_TYPE_MASK);
            if (palettized == 1) {
                bank =
                    (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
            }
            listing = UNLISTED;
        } else {
            palettized =
                njCheckPaletteType(pvrt.nTextureType & NJD_TEXFMT_TYPE_MASK);
            index =
                njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (palettized == 1) {
                bank =
                    (texname->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
                if (index < 0) {
                    listing = UNLISTED;
                } else {
                    bank_index = njSearchTexList3(
                        _nj_texmemlist, _nj_texmemsize, globalIndex, bank);
                    if (bank_index < 0) {
                        listing = OTHER_BANK;
                    } else {
                        listing = LISTED;
                    }
                }
            } else {
                /* never true: this is the else of globalIndex ==
                 * NO_GLOBALINDEX above */
                if (globalIndex == NO_GLOBALINDEX) {
                    njEntryTexMemList(handle, info, globalIndex, 0, NO_BANK);
                    RECORD(handle)->dummy = NJD_TEXERR_GLOBALINDEX;
                    RECORD(handle)->count = 0;
                    _nj_texerr_.texerr = NJD_TEXERR_GLOBALINDEX;
                    return -1;
                }
                if (index < 0) {
                    listing = UNLISTED;
                } else {
                    listing = LISTED;
                }
            }
        }
    }

    switch (listing) {
    case OTHER_BANK:
        other = &_nj_texmemlist[index];
        if (other->texaddr & TEXMEM_LOADED) {
            switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
            case READAREA_VIDEO:
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  other->texaddr, bank);
                RECORD(handle)->count = other->count;
                RECORD(handle)->dummy = 0;
                njAddTextureCount(globalIndex);
                break;
            case NJD_TEXATTR_CACHE:
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromMemory(texname,
                                                        &other->texinfo)) < 0) {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = -result;
                        /* no effect, here and in the else below:
                         * njEntryTexMemList has just set the record's flags to
                         * TEXMEM_LOADED alone */
                        RECORD(handle)->texaddr &= ~TEXMEM_SURFACE_OWNER;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    } else {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = 0;
                        RECORD(handle)->texaddr &= ~TEXMEM_SURFACE_OWNER;
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_CACHED,
                                                other->texinfo.texaddr);
                    }
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED | TEXMEM_LOADED, bank);
                    RECORD(handle)->count = other->count;
                    RECORD(handle)->dummy = 0;
                }
                break;
            case NJD_TEXATTR_BOTH:
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromMemory(texname,
                                                        &other->texinfo)) < 0) {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = -result;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    } else {
                        njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                          TEXMEM_LOADED, bank);
                        RECORD(handle)->count = other->count;
                        RECORD(handle)->dummy = 0;
                        njSetFlagAddrAllTexture(globalIndex,
                                                TEXMEM_CACHED | TEXMEM_LOADED,
                                                other->texinfo.texaddr);
                    }
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED | TEXMEM_LOADED, bank);
                    RECORD(handle)->count = other->count;
                    RECORD(handle)->dummy = 0;
                    njAddTextureCount(globalIndex);
                }
                break;
            }
        } else {
            switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
            case READAREA_VIDEO:
            case NJD_TEXATTR_BOTH:
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED, bank);
                    RECORD(handle)->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                      TEXMEM_CACHED, bank);
                    RECORD(handle)->dummy = 0;
                    njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                            other->texinfo.texaddr);
                    other->texaddr |= TEXMEM_SURFACE_OWNER;
                }
                break;
            case NJD_TEXATTR_CACHE:
                njEntryTexMemList(handle, &other->texinfo, globalIndex,
                                  TEXMEM_CACHED, bank);
                RECORD(handle)->dummy = 0;
                break;
            }
        }
        break;

    case LISTED:
        /* @bug index is the global index's first record, in whatever palette
         * bank. a palettized name takes it over bank_index, its own bank's
         * record. so where that record comes later, the name takes another
         * bank's */
        other = &_nj_texmemlist[index];
        texname->texaddr = (Uint32)other;
        switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
        case READAREA_VIDEO:
            if (other->texaddr & TEXMEM_LOADED) {
                if (palettized) {
                    njAddTextureCount(globalIndex);
                } else {
                    other->count++;
                }
            } else {
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                                other->texinfo.texaddr);
                        other->texaddr |= TEXMEM_SURFACE_OWNER;
                    } else {
                        njSetTextureParam(other);
                        other->texaddr |= TEXMEM_LOADED;
                        other->count++;
                    }
                }
            }
            break;
        case NJD_TEXATTR_CACHE:
            if (!(other->texaddr & TEXMEM_CACHED)) {
                if ((result = njLoadCacheFromMemory(texname, &other->texinfo)) <
                    0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_CACHED,
                                                other->texinfo.texaddr);
                    } else {
                        other->texaddr |= TEXMEM_CACHED;
                    }
                }
            }
            break;
        case NJD_TEXATTR_BOTH:
            if (other->texaddr & TEXMEM_LOADED) {
                if (!(other->texaddr & TEXMEM_CACHED)) {
                    if ((result = njLoadCacheFromMemory(texname,
                                                        &other->texinfo)) < 0) {
                        other->dummy = -result;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    } else {
                        other->dummy = 0;
                        if (palettized) {
                            njSetFlagAddrAllTexture(
                                globalIndex, TEXMEM_CACHED | TEXMEM_LOADED,
                                other->texinfo.texaddr);
                        } else {
                            other->texaddr |= TEXMEM_CACHED;
                            other->count++;
                        }
                    }
                } else {
                    if (palettized) {
                        njAddTextureCount(globalIndex);
                    } else {
                        other->count++;
                    }
                }
            } else {
                if ((result = njLoadTexMemFromMemory(texname,
                                                     &other->texinfo)) < 0) {
                    other->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    other->dummy = 0;
                    if (palettized) {
                        njSetFlagAddrAllTexture(globalIndex, TEXMEM_LOADED,
                                                other->texinfo.texaddr);
                        other->texaddr |= TEXMEM_SURFACE_OWNER;
                    } else {
                        njSetTextureParam(other);
                        other->texaddr |= TEXMEM_LOADED;
                        other->count++;
                    }
                }
            }
            break;
        }
        break;

    case UNLISTED:
        load_info = njTexMemList(globalIndex);
        njMemCopy(load_info, info, sizeof(NJS_TEXINFO));
        switch (texname->attr & NJD_TEXATTR_READAREA_MASK) {
        case READAREA_VIDEO:
            if ((result = njLoadTexMemFromMemory(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            } else {
                njEntryTexMemList(handle, load_info, globalIndex, TEXMEM_LOADED,
                                  bank);
                RECORD(handle)->dummy = 0;
                if (palettized) {
                    RECORD(handle)->texaddr |= TEXMEM_SURFACE_OWNER;
                }
            }
            break;
        case NJD_TEXATTR_CACHE:
            if ((result = njLoadCacheFromMemory(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            } else {
                njEntryTexMemList(handle, load_info, globalIndex, TEXMEM_CACHED,
                                  bank);
                RECORD(handle)->dummy = 0;
            }
            break;
        case NJD_TEXATTR_BOTH:
            if ((result = njLoadCacheFromMemory(texname, load_info)) < 0) {
                njEntryTexMemList(handle, load_info, globalIndex, 0, bank);
                RECORD(handle)->dummy = -result;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            } else {
                if ((result = njLoadTexMemFromMemory(texname, load_info)) < 0) {
                    njEntryTexMemList(handle, load_info, globalIndex,
                                      TEXMEM_CACHED, bank);
                    RECORD(handle)->dummy = -result;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    njEntryTexMemList(handle, load_info, globalIndex,
                                      TEXMEM_CACHED | TEXMEM_LOADED, bank);
                    RECORD(handle)->dummy = 0;
                    if (palettized) {
                        RECORD(handle)->texaddr |= TEXMEM_SURFACE_OWNER;
                    }
                }
            }
            break;
        }
        break;
    }
    return 1;
}
