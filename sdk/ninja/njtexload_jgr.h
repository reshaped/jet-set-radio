#ifndef NJTEXLOAD_JGR_H
#define NJTEXLOAD_JGR_H

#include <ninja.h>

/* a PVRT chunk's header after its size, as njLoadPvrHeader copies it out */
typedef struct {
    Uint32 nTextureType;
    Uint16 nWidth;
    Uint16 nHeight;
} NJS_PVRHEADERDATA;

/* read the chunks at data through the first PVRT chunk, whose header goes to
 * header. *globalIndex takes the index of a GBIX chunk before it, or -1 when
 * there is none. it returns the address of the texels. at a chunk of any other
 * name it returns null, with header not written */
Uint32 *njLoadPvrHeader(NJS_PVRHEADERDATA *header, Uint32 *globalIndex,
                        Uint32 *data);
/* copy the texels at info->texaddr to a new texture cache block, and point
 * info->texaddr at the copy. it returns 1, or -NJD_TEXERR_SURFACE when
 * njGetInfoMemory, called first, can't create info's surface. when no free
 * block of the cache is large enough, it returns -NJD_TEXERR_MAINMEMORY. either
 * failure sets _nj_texerr_. texname goes unread */
Sint32 njLoadCacheFromMemory(NJS_TEXNAME *texname, NJS_TEXINFO *info);
/* add one user to every texture record with globalIndex */
void njAddTextureCount(Uint32 globalIndex);
/* read the open file's chunks through its PVRT chunk, then rewind the file.
 * it steps over no chunk by its size, so a word inside one can pass for a
 * name. *globalIndex takes the file's GBIX index, where the file has one other
 * than -1. otherwise it takes the highest index at or below
 * _nj_user_globalIndex that no record has. _nj_user_globalIndex moves down to
 * that index. it returns 1 for a palettized texture and 0 for any other. when a
 * read fails, it returns -NJD_TEXERR_HEADER. the file then stays where the read
 * left it, and *globalIndex is not written */
Sint32 njCheckFileInfo(Uint32 *globalIndex);

#endif
