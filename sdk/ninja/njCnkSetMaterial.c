#include "ninja/njcnkmodel.h"

/* a chunk's type, the low byte of its header */
#define CHUNK_TYPE 0xff

/* the colors a material chunk holds, as bits of its type above NJD_MATOFF */
#define MATERIAL_DIFFUSE 1
#define MATERIAL_AMBIENT 2
#define MATERIAL_SPECULAR 4

void njSetkmCnkBlendMode(Uint32 attr);

/* the scale from an 8-bit color channel to a float one. it is 1/255 to six
 * digits, which is not the float nearest 1/255 */
#define COLOR_SCALE 0.00392157F

/* write c's four channels at dest, high byte first, as NJS_ARGB orders them */
#define UNPACK_COLOR(dest, c)                                                  \
    *(dest)++ = (((c) >> 24) & 0xff) * COLOR_SCALE;                            \
    *(dest)++ = (((c) >> 16) & 0xff) * COLOR_SCALE;                            \
    *(dest)++ = (((c) >> 8) & 0xff) * COLOR_SCALE;                             \
    *(dest) = ((c) & 0xff) * COLOR_SCALE

void njCnkSetMaterial(Uint32 attr, Uint32 *data, NJS_ARGB *diffuse,
                      NJS_ARGB *ambient, NJS_ARGB *specular)
{
    register Uint32 type;
    register Uint32 color;
    register Float *material;
    register Float *diff;
    register Float *amb;
    register Float *spec;

    spec = (Float *)specular;
    type = (attr & CHUNK_TYPE) - NJD_MATOFF;
    if (type & MATERIAL_DIFFUSE) {
        color = *data++;
        if (_nj_control_3d_flag_ & NJD_CONTROL_3D_CONSTANT_MATERIAL) {
            diff = (Float *)diffuse;
            material = (Float *)&_nj_constant_material_;
            *diff++ = *material++;
            *diff++ = *material++;
            *diff++ = *material++;
            *diff = *material;
        } else if (diffuse) {
            diff = (Float *)diffuse;
            if (_nj_control_3d_flag_ & NJD_CONTROL_3D_OFFSET_MATERIAL) {
                material = (Float *)&_nj_constant_material_;
                *diff++ = ((color >> 24) & 0xff) * COLOR_SCALE + *material++;
                *diff++ = ((color >> 16) & 0xff) * COLOR_SCALE + *material++;
                *diff++ = ((color >> 8) & 0xff) * COLOR_SCALE + *material++;
                *diff = (color & 0xff) * COLOR_SCALE + *material;
            } else {
                UNPACK_COLOR(diff, color);
            }
        }
    }
    if (type & MATERIAL_AMBIENT) {
        color = *data++;
        if (ambient) {
            amb = (Float *)ambient;
            UNPACK_COLOR(amb, color);
        }
    }
    if (type & MATERIAL_SPECULAR) {
        color = *data++;
        if (spec) {
            UNPACK_COLOR(spec, color);
        }
    }
    njSetkmCnkBlendMode(attr);
}
