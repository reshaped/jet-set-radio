/* the chunks of a PVR texture file, for Ninja's texture loaders */
#ifndef NJPVR_H
#define NJPVR_H
#include <sg_xpt.h>

/* a chunk is a name, a size and then size bytes more. a name is four ASCII
 * bytes, defined here as the little-endian word they read as. a GBIX chunk
 * holds a texture's global index, and a PVRT chunk its header and texels */
#define GBIX 0x58494247
#define PVRT 0x54525650
#define PVPL 0x4c505650
#define PVMH 0x484d5650
#define IMGC 0x43474d49
#define PVMI 0x494d5650
#define COMM 0x4d4d4f43
#define MDLN 0x4e4c444d
#define CONV 0x564e4f43

/* the bytes of a chunk's name, and of its size word */
#define CHUNK_WORD_BYTES 4

/* a GBIX chunk from its name through its global index */
struct gbix_chunk {
    Uint32 name;
    Uint32 size;
    Uint32 globalIndex;
};

/* a PVRT chunk after its name, before the texels */
struct pvrt_header {
    Uint32 size;
    Uint32 type; /* NJD_TEXFMT_ bits: a color format and a texture type */
    Uint16 width;
    Uint16 height;
};

/* the bytes of a PVRT chunk's type, width and height, which its size counts
 * before the texels */
#define PVRT_HEADER_DATA_SIZE 8

/* a PVRT chunk from its name to the texels: its name, then pvrt_header */
struct pvrt_chunk {
    Uint32 name;
    Uint32 size;
    Uint32 type;
    Uint16 width;
    Uint16 height;
};

/* its fields after size have the names and types of NJS_TEXPALETTE's after
 * palette */
struct pvpl_header {
    Uint32 size;
    Uint16 mode;
    Sint16 bank;
    Sint16 offset;
    Sint16 count;
};

/* a mipmapped texture's dummy bytes. a twiddled mipmapped texture's texels are
 * copied this far into its surface. a mipmapped texture's size adds them to its
 * image's bytes. njCalcTextureSize and njCalcTextureSize2 leave them out of a
 * twiddled mipmap's size */
#define NJD_PVR_MM_DUMMYBYTE 4

#endif
