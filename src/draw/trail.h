#ifndef JGR_DRAW_TRAIL_H
#define JGR_DRAW_TRAIL_H

#include "motion/vec3.h"

/* a vertex of a textured strip: Ninja's NJS_TEXTURE_VTX, its position a
 * vector. color is packed ARGB. njDrawTexture3DExSetData puts the position
 * through the current matrix */
typedef struct {
    Vec3 position;
    float u, v;
    unsigned color;
} TrailVertex;

/* njDrawTexture3DExStart opens a packet of strips. the packet goes to the
 * translucent list where translucent is 1, and else to the opaque. each
 * njDrawTexture3DExSetData adds count vertices to it as one strip.
 * njDrawTexture3DExEnd closes it */
void njDrawTexture3DExStart(int translucent);
void njDrawTexture3DExSetData(TrailVertex *points, int count);
void njDrawTexture3DExEnd(void);

#endif
