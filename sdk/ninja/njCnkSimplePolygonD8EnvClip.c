#define DRAW_STRIP njCnkSimplePolygonD8EnvClip
#define ENVIRONMENT
/* this untextured strip clips with the textured environment strips' near
 * clipper, which takes its UVs from the normals */
#define NEAR_CLIP njCnkSimpleTextureD8EnvNearClip
#include "ninja/njcnksimpled8strip.h"
