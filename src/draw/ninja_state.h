#ifndef JGR_DRAW_NINJA_STATE_H
#define JGR_DRAW_NINJA_STATE_H

#include "camera/view.h"

#define NJD_CONTROL_3D_NO_CLIP_CHECK 0x00000002
#define NJD_CONTROL_3D_CONSTANT_ATTR 0x00000004
#define NJD_CONTROL_3D_CONSTANT_MATERIAL 0x00000010
#define NJD_CONTROL_3D_OFFSET_MATERIAL 0x00000020
#define NJD_CONTROL_3D_SHADOW 0x00000400
#define NJD_CONTROL_3D_CNK_CONSTANT_ATTR 0x800
#define NJD_CONTROL_3D_TRANS_MODIFIER 0x2000
/* while it is set, Ninja's simple chunk draws reverse each strip's winding,
 * as a mirrored model needs */
#define NJD_CONTROL_3D_MIRROR_MODEL 0x80000000

/* a chunk strip's flags, as njSetConstantAttr's masks take them: ignore
 * light, ignore specular, ignore ambient and use alpha */
#define NJD_FST_IL 0x00000100
#define NJD_FST_IS 0x00000200
#define NJD_FST_IA 0x00000400
#define NJD_FST_UA 0x00000800

/* an angle is in 1/65536 turns */
void njSetPerspective(int angle);
void njInitCamera(Camera *camera);
void njSetCamera(Camera *camera);
void njSetCameraAngle(Camera *camera, int angle);

/* opaque black, as a packed ARGB color */
#define OPAQUE_BLACK 0xff000000

/* njSetBackColor takes the packed colors of three of the screen's corners.
 * njControl3D sets the flags whole: it doesn't add to the last call's. under
 * NJD_CONTROL_3D_CNK_CONSTANT_ATTR, njSetConstantAttr's masks make a chunk
 * strip with flags f draw with (f & and_mask) | or_mask */
#ifdef NONMATCHING
/* the port's arm takes Ninja's own types */
#include <sg_xpt.h>
void njSetBackColor(Uint32 top_left, Uint32 top_right, Uint32 bottom_left);
void njControl3D(Uint32 flags);
void njSetConstantAttr(Uint32 and_mask, Uint32 or_mask);
#else
void njSetBackColor(unsigned top_left, unsigned top_right,
                    unsigned bottom_left);
void njControl3D(unsigned flags);
void njSetConstantAttr(unsigned and_mask, unsigned or_mask);
#endif

/* the light of Ninja's easy chunk draws, and the light of its simple ones.
 * each has a direction, an intensity with an ambient term, and a color */
void njCnkSetEasyLight(float x, float y, float z);
void njCnkSetEasyLightIntensity(float intensity, float ambient);
void njCnkSetEasyLightColor(float red, float green, float blue);
void njCnkSetSimpleLight(float x, float y, float z);
void njCnkSetSimpleLightIntensity(float intensity, float ambient);
void njCnkSetSimpleLightColor(float red, float green, float blue);

#endif
