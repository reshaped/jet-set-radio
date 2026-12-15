#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>
#include "ninja/chunkstrips.h"

#define TEXTURED
static Uint32 *split_triangle(ChunkVertex *a, ChunkVertex *b, ChunkVertex *c,
                              Uint32 *sq, Float u0, Float v0, Float u1,
                              Float v1, Float u2, Float v2);

#define DRAW_STRIP draw_chunk_texture
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP

#define LIT
#define DRAW_STRIP draw_lit_chunk_texture
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP
#undef LIT

#include "ninja/chunkstripsplit.h"

#define NEAR_CLIP
#define DRAW_STRIP draw_chunk_texture_clipped
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP

#define LIT
#define DRAW_STRIP draw_lit_chunk_texture_clipped
#include "ninja/chunkstripdraw.h"
