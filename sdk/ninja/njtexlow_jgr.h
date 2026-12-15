#ifndef NJTEXLOW_JGR_H
#define NJTEXLOW_JGR_H

#include <ninja.h>

/* copy size bytes of data into surface's texture memory, offset bytes in.
 * offset and size are each rounded down to a multiple of 4. a twiddled
 * mipmapped texture's copy starts NJD_PVR_MM_DUMMYBYTE further in. the copy
 * stops at surface->TextureSize. it returns KMSTATUS_INVALID_ADDRESS when the
 * copy would start at or past that size, and 0 otherwise. a size under 4
 * copies nothing. a small VQ texture takes offset and size as they are. it
 * returns 0 for one, wherever the copy would start */
Sint32 njLoadTexturePart(NJS_TEXSURFACE *surface, void *data, Uint32 offset,
                         Uint32 size);
/* copy the whole texture at data into surface's texture memory. it always
 * returns 0 */
Sint32 njLoadTextureLow(NJS_TEXSURFACE *surface, void *data);

#endif
