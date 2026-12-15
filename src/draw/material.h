#ifndef JGR_DRAW_MATERIAL_H
#define JGR_DRAW_MATERIAL_H

#ifdef NONMATCHING
#include <sg_xpt.h>
#include <njtypes.h>
#undef UV
#endif

typedef struct {
    float alpha, red, green, blue;
} NinjaMaterial;

/* Ninja's constant material, which it copies. while njControl3D holds
 * NJD_CONTROL_3D_CONSTANT_MATERIAL it replaces a chunk material's diffuse
 * color. under NJD_CONTROL_3D_OFFSET_MATERIAL it is added to that color. the
 * port's arm converts to Ninja's NJS_ARGB */
#ifdef NONMATCHING
void njSetConstantMaterial(NJS_ARGB *material);

static inline void set_constant_material(const NinjaMaterial *material)
{
    NJS_ARGB argb;
    argb.a = material->alpha;
    argb.r = material->red;
    argb.g = material->green;
    argb.b = material->blue;
    njSetConstantMaterial(&argb);
}
#else
void njSetConstantMaterial(NinjaMaterial *material);
#define set_constant_material(material) njSetConstantMaterial(material)
#endif

#endif
