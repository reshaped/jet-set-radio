#define DRAW_STRIP njCnkSimplePolygonD8EnvDbClip
#define ENVIRONMENT
#define DOUBLE_SIDED
/* this untextured strip clips with the textured environment strips' near
 * clipper, which takes its UVs from the normals */
#define NEAR_CLIP njCnkSimpleTextureD8EnvDbNearClip
#include "ninja/njcnksimpled8strip.h"
