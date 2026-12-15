#include <kamui.h>
#include <machine.h>
#include <sg_xpt.h>
#include "ninja/chunkstrips.h"

static Uint32 *split_triangle(ChunkVertex *a, ChunkVertex *b, ChunkVertex *c,
                              Uint32 *sq);

#define DRAW_STRIP draw_chunk_polygon
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP

#define LIT
#define DRAW_STRIP draw_lit_chunk_polygon
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP
#undef LIT

#include "ninja/chunkstripsplit.h"

#define NEAR_CLIP
#define DRAW_STRIP draw_chunk_polygon_clipped
#include "ninja/chunkstripdraw.h"
#undef DRAW_STRIP

#define LIT
#define DRAW_STRIP draw_lit_chunk_polygon_clipped
#include "ninja/chunkstripdraw.h"
