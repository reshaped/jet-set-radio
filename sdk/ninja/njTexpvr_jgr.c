/* njTexpvr.c under NJ_TEX_CHECK_FORMAT, where Ninja's own functions fill in
 * a surface. njGetSurfacePvr calls njCreateTextureSurface, which allocates
 * video memory. njGetInfoPvr calls njCheckTextureFormatLow, which allocates
 * none */
#define NJ_TEX_CHECK_FORMAT
#include "ninja/njTexpvr.c"
