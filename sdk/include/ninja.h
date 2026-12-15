/* Ninja, the SDK's 3D library, which draws through Kamui. its floating-point
 * code needs FPSCR's SZ and PR at 0, as compiled C leaves them */
#ifndef NINJA_H
#define NINJA_H
#include <sg_xpt.h>
#include <njtypes.h> /* IWYU pragma: export */

/* a light's type bits, which njCreateLight stores in attr.lsrc. the chunk
 * draws are lit by a queued light whose type is exactly NJD_SPEC_DIR,
 * NJD_SPEC_POINT or NJD_SPOT_LIGHT. they skip a light of any other type */
#define NJD_AMBIENT 0x01
#define NJD_DIR_LIGHT 0x02
#define NJD_POINT_LIGHT 0x04
#define NJD_SPOT_LIGHT 0x08
#define NJD_SPEC_DIR 0x10
#define NJD_SPEC_POINT 0x20
#define NJD_USER_LIGHT 0x40
#define NJD_SIMPLE_LIGHT 0x80
#define NJD_PHONG_DIR (NJD_AMBIENT | NJD_DIR_LIGHT | NJD_SPEC_DIR)
#define NJD_PHONG_POINT (NJD_AMBIENT | NJD_POINT_LIGHT | NJD_SPEC_POINT)
/* append l to the created lights, turned on, with type in attr.lsrc. once
 * NJD_LIGHT_MAX lights exist, l is neither added nor initialized.
 *
 * l starts at the origin, on an identity matrix. it faces (0, 0, -1). its ARGB
 * is (0, 1, 1, 1). its ambient, diffuse and specular intensities are 0.2, 1
 * and 0.3. its range is 1 to 65535. its inner and outer angles are 1820 and
 * 5461, in 1/65536 turns. ltcal is derived from these and from
 * _nj_light_material_.exponent. attr.func is left as it was */
void njCreateLight(NJS_LIGHT *l, Int type);
void njDeleteLight(NJS_LIGHT *l);
void njSetLightDirection(NJS_LIGHT *l, Float x, Float y, Float z);
void njSetLightColor(NJS_LIGHT *l, Float r, Float g, Float b);
void njSetLightIntensity(NJS_LIGHT *l, Float spc, Float dif, Float amb);
void njSetLightAlpha(NJS_LIGHT *l, Float a);
void njSetLightAngle(NJS_LIGHT *l, Angle iang, Angle oang);
void njSetLightRange(NJS_LIGHT *l, Float nrang, Float frang);
void njSetLightLocation(NJS_LIGHT *l, Float x, Float y, Float z);
void njLightOn(NJS_LIGHT *l);
void njLightOff(NJS_LIGHT *l);
void njUnitLightMatrix(NJS_LIGHT *l);
void njTranslateLight(NJS_LIGHT *l, Float x, Float y, Float z);
void njTranslateLightV(NJS_LIGHT *l, NJS_VECTOR *v);
void njRotateLightX(NJS_LIGHT *l, Angle ang);
void njRotateLightY(NJS_LIGHT *l, Angle ang);

void njCalculateLightsRGB(NJS_ARGB *color, NJS_POINT3 *point,
                          NJS_VECTOR *normal, Int reverse);
void njCalculateLightsRGBVertex(NJS_ARGB *color, NJS_POINT3 *point,
                                NJS_VECTOR *normal, Int reverse);
void njCalculateLightsRGBPacked(Uint32 *color, NJS_POINT3 *point,
                                NJS_VECTOR *normal, Int reverse);
void njCalculateLightsRGBPackedVertex(Uint32 *color, NJS_POINT3 *point,
                                      NJS_VECTOR *normal, Int reverse);
void njCheckLightMaterials(Int flags);
void njSetQueue(void);
void njSetLightMaterials(void);
void njCalcLightMatrices(void);
void njDrawModelSub(NJS_MODEL *volatile model);
void njResetQueue(void);
void njCalcLightMaterials(void);
void njGetLightDistance(NJS_POINT3 *point);
void njSetEasyLight(Float x, Float y, Float z);
void njSetEasyLightIntensity(Float inten, Float ambient);
void njSetEasyLightColor(Float r, Float g, Float b);

/* njInitSystem's display modes and frame buffer formats. NJD_DSP_MASK selects
 * the bits of mode that Kamui takes as its display mode. mode & 3 is the video
 * output. KM_VGA there makes the screen 640 by 480, and any other value takes
 * the connected cable's output. NJD_DSP_ANTI asks for anti-aliasing */
#define NJD_DSP_WIDTH_640 0x010
#define NJD_DSP_HEIGHT_480 0x020
#define NJD_DSP_ANTI 0x00010000
#define NJD_DSP_MASK 0x00000fff
#define NJD_RESOLUTION_VGA 0x01
#define NJD_RESOLUTION_640x480_NTSCI 0x34
#define NJD_RESOLUTION_640x480_NTSCNI 0x38
#define NJD_FRAMEBUFFER_MODE_RGB565 0
#define NJD_FRAMEBUFFER_MODE_RGB555 1
#define NJD_FRAMEBUFFER_MODE_ARGB1555 3
#define NJD_FRAMEBUFFER_MODE_RGB888 4
#define NJD_FRAMEBUFFER_MODE_ARGB8888 5
/* set up the display, Kamui and Ninja's state. count is the vertical blanks to
 * a frame. frame must be one of the formats above */
void njInitSystem(Int mode, Int frame, Int count);
/* change the display mode, frame buffer format and count without initializing
 * Kamui's device again. the screen's center, the 2D clip and the draw counts
 * are reset. _nj_display_mode_ keeps the mode njInitSystem took */
void njChangeSystem(Int mode, Int frame, Int count);
void njExitSystem(void);
/* a copy of a Kamui vertex context. njGetSystemAttr fills one from the current
 * context, and njSetSystemAttr makes one current */
#define NJD_SYS_ATTR_SIZE 192
typedef Sint8 NJS_SYS_ATTR[NJD_SYS_ATTR_SIZE];

/* njColorBlendingMode's targets and modes */
#define NJD_SOURCE_COLOR 0
#define NJD_DESTINATION_COLOR 1
#define NJD_COLOR_BLENDING_BOTHINVALPHA 0
#define NJD_COLOR_BLENDING_BOTHSRCALPHA 1
#define NJD_COLOR_BLENDING_DESTALPHA 2
#define NJD_COLOR_BLENDING_DESTCOLOR 3
#define NJD_COLOR_BLENDING_INVDESTALPHA 4
#define NJD_COLOR_BLENDING_INVDESTCOLOR 5
#define NJD_COLOR_BLENDING_INVSRCALPHA 6
#define NJD_COLOR_BLENDING_INVSRCCOLOR 7
#define NJD_COLOR_BLENDING_SRCALPHA 8
#define NJD_COLOR_BLENDING_SRCCOLOR 9
#define NJD_COLOR_BLENDING_ONE 10
#define NJD_COLOR_BLENDING_ZERO 11

#define NJD_SA_ONE 0x20000000
#define NJD_SA_SRC 0x80000000
#define NJD_SA_INV_SRC 0xa0000000
#define NJD_SA_MASK 0xe0000000
#define NJD_DA_ONE 0x04000000
#define NJD_DA_INV_SRC 0x14000000
#define NJD_DA_MASK 0x1c000000
#define NJD_FLAG_IGNORE_LIGHT 0x02000000
#define NJD_FLAG_USE_FLAT 0x01000000
#define NJD_FLAG_DOUBLE_SIDE 0x00800000
#define NJD_FLAG_USE_ENV 0x00400000
#define NJD_FLAG_USE_TEXTURE 0x00200000
#define NJD_FLAG_USE_ALPHA 0x00100000
#define NJD_FLAG_IGNORE_SPECULAR 0x00080000
#define NJD_FLAG_CLAMP_U 0x00010000
#define NJD_FLAG_CLAMP_V 0x00008000
#define NJD_FILTER_BILINEAR 0x00002000
#define NJD_D_100 0x00000400

/* attr bits of njDrawPolygon2D and njDrawPolygon3D */
#define NJD_DRAW_MASK 0x0000000f
#define NJD_DRAW_NORMAL 0x00000000
#define NJD_DRAW_FAN 0x00000001
#define NJD_DRAW_CONNECTED 0x00000002
#define NJD_FILL 0x00000020
#define NJD_TRANSPARENT 0x00000040
#define NJD_USE_TEXTURE 0x80000000

void njInit3D(NJS_VERTEX_BUF *vbuf, Int vn);
#define NJD_CONTROL_3D_DISP_AXIS 0x00000001
#define NJD_CONTROL_3D_NO_CLIP_CHECK 0x00000002
#define NJD_CONTROL_3D_CONSTANT_ATTR 0x00000004
#define NJD_CONTROL_3D_ENABLE_ALPHA 0x00000008
#define NJD_CONTROL_3D_CONSTANT_MATERIAL 0x00000010
#define NJD_CONTROL_3D_OFFSET_MATERIAL 0x00000020
#define NJD_CONTROL_3D_DEPTH_QUEUE 0x00000040
#define NJD_CONTROL_3D_VERTEX_OFFSET 0x00000080
#define NJD_CONTROL_3D_MODEL_CLIP 0x00000100
#define NJD_CONTROL_3D_CONSTANT_TEXTURE_MATERIAL 0x00000200
#define NJD_CONTROL_3D_SHADOW 0x00000400
#define NJD_CONTROL_3D_SHADOW_OPAQUE 0x00001000
/* the easy and simple chunk draws send no part of a triangle that crosses
 * z = 1 */
#define NJD_CONTROL_3D_DISABLE_NEAR_CLIP 0x00010000
/* each UV offset of the environment-mapped simple chunk draws is 0.5 plus
 * _nj_uv_scroll_u_ or _nj_uv_scroll_v_ */
#define NJD_CONTROL_3D_ENV_UV_SCROLL 0x00020000
/* the simple chunk draws reverse every facing test */
#define NJD_CONTROL_3D_MIRROR_MODEL 0x80000000
void njControl3D(Uint32 flag);
void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr);
void njSetConstantMaterial(NJS_ARGB *mat);
void njSetDepthQueue(Float dnear, Float dfar);
/* make m the matrix stack, with room for n matrices and m[0] its only entry.
 * m must start on a 32-byte boundary. m[0] and XMTRX scale x and y by -1.
 * flag goes to _nj_matrix_flag_ */
void njInitMatrix(NJS_MATRIX *m, Sint32 n, Int flag);
void njInitShape(Float *buf);
/* a null texture selects Ninja's own font, and size and attr go unread */
void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr);
void njExitPrint(void);
void njPrintSize(Uint16 size);
/* a position in characters for the njPrint functions: x in the high half and y
 * in the low */
#define NJM_LOCATION(x, y) ((x) << 16 | (y))
void njPrintColor(Uint32 c);
void njPrintC(Int loc, const char *s);
void njPrintD(Int loc, Int val, Int digit);
void njPrintB(Int loc, Uint32 val, Int digit);
void njPrintH(Int loc, Uint32 val, Int digit);
/* print val at loc with five decimals, after a '-' where val is negative.
 * zeros pad its integer part to digit places. val must have at most 13 digits
 * before its point, and digit must be from that count up to 13. outside those
 * bounds, it writes outside the stack buffer the number is formatted in */
void njPrintF(Int loc, Float val, Int digit);
void njPrint(Int loc, const char *fmt, ...);

/* set v's matrix to the unit matrix, and its position to the origin. its
 * direction is (0, 0, -1), and its roll 0. each absolute field takes the same
 * value */
void njInitView(NJS_VIEW *v);
/* build v->m from v's position, direction and roll, as njSetCamera builds a
 * camera's matrix. the direction must not be 0. v becomes the current view,
 * and njClearMatrix empties the matrix stack to a base made from v->m */
void njSetView(NJS_VIEW *v);
/* empty the matrix stack to its base. the base takes c's view matrix,
 * followed by a scale of -1 in x and y. c's view matrix moves c's position to
 * the origin. the matrix then turns a point about y and then x, which bring
 * c's direction onto +z. its last turn is by -c->roll about z. copy the base
 * to _nj_view_matrix_ and XMTRX. set _nj_screen_.dist from c's angle of view,
 * the screen's width and _nj_scr_aspect_x_. _nj_near_clip_ and _nj_far_clip_
 * take n_clip and f_clip, negated. c's direction must not be 0 */
void njSetCamera(NJS_CAMERA *c);
void njPointCameraInterest(NJS_CAMERA *c, Float x, Float y, Float z);
/* add ang to c->roll. turn c->lx and c->ly by ang about c's view direction,
 * and scale each to unit length. the view direction must be unit length, as
 * njRotate's axis must be */
void njRollCameraInterest(NJS_CAMERA *c, Angle ang);
/* set c->ang, the angle of view, to ang */
void njSetCameraAngle(NJS_CAMERA *c, Angle ang);
void njRotateViewXRelative(NJS_VIEW *v, Angle ang);
void njRotateViewYRelative(NJS_VIEW *v, Angle ang);
void njRotateViewZRelative(NJS_VIEW *v, Angle ang);
void njTranslateViewRelative(NJS_VIEW *v, Float x, Float y, Float z);
void njRotateViewXAbsolute(NJS_VIEW *v, Angle ang);
void njRotateViewYAbsolute(NJS_VIEW *v, Angle ang);
void njRotateViewZAbsolute(NJS_VIEW *v, Angle ang);
void njTranslateViewAbsolute(NJS_VIEW *v, Float x, Float y, Float z);
/* copy s's dist, cx and cy to _nj_screen_. s's w and h go unread, and
 * _nj_screen_ keeps its own */
void njSetScreen(NJS_SCREEN *s);
/* set _nj_screen_.dist to _nj_screen_.w / (2 * njTan(ang >> 1)). at that
 * distance the screen's width spans an angle of view of ang. unlike
 * njSetCamera, it doesn't divide the distance by _nj_scr_aspect_x_ */
void njSetPerspective(Angle ang);
void njClipZ(Float n, Float f);
/* njUserClipping's modes. p[0] and p[1] are the corner tiles of the clip
 * rectangle, 32 pixels to a tile. every mode reads them */
#define NJD_CLIP_DISABLE 0
#define NJD_CLIP_INSIDE 2
#define NJD_CLIP_OUTSIDE 3
void njUserClipping(Int mode, NJS_POINT2 *p);
/* the five lists of Kamui's vertex buffer, from KM_OPAQUE_POLYGON to
 * KM_PUNCHTHROUGH_POLYGON */
#define VERTEX_LISTS 5
/* what njGetSystemInfo reports, from Kamui's metrics. NativeLimit and
 * NativeCurrent are NativeITPLimit and NativeLastITPCurrent of Kamui's first
 * NativeParams entry. NativePeak is the greatest NativeCurrent the calls have
 * seen. each array holds a size for each vertex list. CurrentVertexBufSize
 * counts the bytes a list has taken since njWaitVSync or njFlipFrameBuffer last
 * returned. LastTATime and LastRenderTime are in microseconds */
typedef struct {
    Uint32 NativeLimit;
    Uint32 NativeCurrent;
    Uint32 NativePeak;
    Uint32 InternalVertexBufSize[VERTEX_LISTS];
    Uint32 MaxVertexBufSize[VERTEX_LISTS];
    Uint32 LastTATime;
    Uint32 LastRenderTime;
    Uint32 CurrentVertexBufSize[VERTEX_LISTS];
    Uint32 reserved[12];
} NJS_SYSTEMINFO;
/* info->NativePeak must hold the last call's peak, or 0 before the first call
 */
void njGetSystemInfo(NJS_SYSTEMINFO *info);

/* empty the matrix stack to its base, and make the base the current matrix. the
 * base becomes a scale of -1 in x and y, multiplied by the current view's
 * matrix. it is copied to _nj_view_matrix_ and left in XMTRX */
void njClearMatrix();
/* store XMTRX in the current slot and make the next slot current. a null m
 * also stores XMTRX in the new slot. a non-null m is loaded into XMTRX
 * instead, and the new slot is left as it was. it returns TRUE. with
 * _nj_stack_size_ at _nj_max_stack_size_ or more, it returns FALSE and
 * changes nothing. in the original, a non-null m must be 8-byte aligned */
Bool njPushMatrix(NJS_MATRIX *m);
/* drop n matrices from the stack and load XMTRX from the slot that is then
 * current. _nj_stack_size_, the depth, counts the current slot. it returns
 * TRUE for an n below the depth. with n equal to the depth, it returns FALSE
 * and changes nothing. a pop of 0 loads XMTRX from the current slot, which
 * njPushMatrix of a non-null m leaves as it was */
/* @bug the original refuses only an n equal to the depth. a larger n moves the
 * current slot below the stack's base and loads XMTRX from there.
 * _nj_stack_size_ then goes negative. the port returns FALSE for it too */
Bool njPopMatrix(Uint32 n);
/* set m to the unit matrix. a null m selects the current matrix, in XMTRX */
void njUnitMatrix(NJS_MATRIX *m);
/* set the 3 by 3 block of m's first three rows and columns to the unit
 * matrix's. the rest of m stays as it was. a null m selects the current
 * matrix, in XMTRX */
void njUnitRotPortion(NJS_MATRIX *m);
/* set m's fourth row, its translation, to the unit matrix's. a null m selects
 * the current matrix, in XMTRX */
void njUnitTransPortion(NJS_MATRIX *m);
/* copy ms into md. a null md selects the current matrix, in XMTRX. md and ms
 * must not partly overlap */
void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms);
/* copy XMTRX, the current matrix, to m, which must not be null */
void njGetMatrix(NJS_MATRIX *m);
/* set md to ms * md, for row-major matrices. a null md selects the current
 * matrix, in XMTRX. ms is read whole before md is written, so the two may
 * overlap */
void njMultiMatrix(NJS_MATRIX *md, NJS_MATRIX *ms);
/* set m to T * m, where T translates by x, y and z. the matrices act on row
 * vectors, so a translation is a fourth row, and T applies before m. a null m
 * selects the current matrix, in XMTRX */
void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z);
void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v);
/* set m to R * m, where R rotates by ang about unit axis v. a null m selects
 * the current matrix, in XMTRX */
void njRotate(NJS_MATRIX *m, NJS_VECTOR *v, Angle ang);
/* set m to R * m, where R rotates by ang about x for njRotateX, y for
 * njRotateY and z for njRotateZ. a null m selects the current matrix, in
 * XMTRX */
void njRotateX(NJS_MATRIX *m, Angle ang);
void njRotateY(NJS_MATRIX *m, Angle ang);
void njRotateZ(NJS_MATRIX *m, Angle ang);
/* set m to Rx * Ry * Rz * m. Rx rotates by angx about x, Ry by angy about y
 * and Rz by angz about z. a point turns about x first, then y, then z. a null
 * m selects the current matrix, in XMTRX */
void njRotateXYZ(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz);
/* set m to Rz * Rx * Ry * m. Rz rotates by angz about z, Rx by angx about x
 * and Ry by angy about y. a point turns about z first, then x, then y. a null
 * m selects the current matrix, in XMTRX */
void njRotateZXY(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz);
/* invert m in place and return TRUE. fill a matrix whose determinant comes to
 * exactly 0 with 3.4e38 instead, and return FALSE. a null m selects the
 * current matrix, in XMTRX */
Bool njInvertMatrix(NJS_MATRIX *m);
/* return the determinant of m. a null m selects the current matrix, in
 * XMTRX */
Float njDetMatrix(NJS_MATRIX *m);
/* set m to S * m, where S scales by sx, sy and sz. a null m selects the
 * current matrix, in XMTRX */
void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz);
void njScaleV(NJS_MATRIX *m, NJS_VECTOR *v);
/* set m to R * m, where R is the reflection through the plane pl. a null m
 * selects the current matrix, in XMTRX. pl's normal must be a unit vector */
void njMirror(NJS_MATRIX *m, NJS_PLANE *pl);
/* add vs to vd */
void njAddVector(NJS_VECTOR *vd, NJS_VECTOR *vs);
/* subtract vs from vd */
void njSubVector(NJS_VECTOR *vd, NJS_VECTOR *vs);
/* set *pd to the point *ps transformed by m: the row (ps, 1) times m. a null m
 * selects the current matrix, in XMTRX. pd may be ps */
void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd);
/* set *vd to the direction *vs transformed by m: the row (vs, 0) times m. a
 * null m selects the current matrix, in XMTRX. only m's upper 3x3 is read. vd
 * may be vs. while _nj_matrix_flag_ is set, *vd is scaled to unit length */
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd);
void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p);
/* project p3, transformed by m, onto the screen into p2. with x, y and z the
 * transformed point, p2->x = _nj_screen_.cx + _nj_screen_.dist * x / z *
 * _nj_scr_aspect_x_, and p2->y likewise from y and _nj_scr_aspect_y_. a null m
 * selects the current matrix, in XMTRX */
void njProjectScreen(NJS_MATRIX *m, NJS_POINT3 *p3, NJS_POINT2 *p2);
/* return the length of v */
Float njScalor(NJS_VECTOR *v);
/* return the square of v's length */
Float njScalor2(NJS_VECTOR *v);

#ifdef NONMATCHING
#define njAbs(n) __builtin_fabsf((Float)(n))
#else
#define njAbs(n) ((Float)_builtin_fabsf((Float)(n)))
#endif

#define NJM_DEG_ANG(n) ((Angle)(((n) * 65536.0) / 360.0))

/* return the sine of n, an angle in 1/65536 turns, to FSCA's precision. only
 * n's low 16 bits count */
Float njSin(Angle n);
/* return sqrt(n), or -sqrt(-n) for a negative n. in the port, the result has
 * FSRRA's precision */
Float njSqrt(Float n);
/* return 1 / sqrt(n), or -1 / sqrt(-n) for a negative n, to FSRRA's
 * precision */
Float njInvertSqrt(Float n);
/* return the cosine of n, an angle in 1/65536 turns, to FSCA's precision.
 * only n's low 16 bits count */
Float njCos(Angle n);
Float njTan(Angle n);
void njLinear(Float *idata, Float *odata, NJS_SPLINE *attr, Float frame);
/* scale v to unit length and return its former length. v must not be 0 */
Float njUnitVector(NJS_VECTOR *v);
/* return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z, as FIPR computes it */
Float njInnerProduct(NJS_VECTOR *v1, NJS_VECTOR *v2);
/* set ov to v1 x v2 and return its length. v1 and v2 are read whole before
 * ov is written, so ov may be v1 or v2 */
Float njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *ov);
/* set *v to (p1 - p0) x (p2 - p0), not normalized. v must not be p0, p1 or
 * p2 */
void njGetPlaneNormal2(NJS_POINT3 *p0, NJS_POINT3 *p1, NJS_POINT3 *p2,
                       NJS_VECTOR *v);
/* return the distance from p1 to p2, or 0 where its square is below 0.025. in
 * the port, the result has FSRRA's precision */
Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2);
/* return the distance from p to the line l, or 0 where its square is below
 * 0.025. cp, if not null, gets the point of l nearest p. l's direction must
 * not be 0 */
Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp);
/* return the distance from p to the plane pl. cp, if not null, gets the point
 * of pl nearest p. pl's normal must not be 0 */
Float njDistanceP2PL(NJS_POINT3 *p, NJS_PLANE *pl, NJS_POINT3 *cp);
/* return the distance from the line l to the plane pl. for a line parallel to
 * pl, as njIsParalellL2PL tests it, it returns njDistanceP2PL(l's point, pl,
 * cp). any other line crosses pl, and it returns 0. cp, if not null, then
 * gets the crossing point. l's direction and pl's normal must not be 0 */
Float njDistanceL2PL(NJS_LINE *l, NJS_PLANE *pl, NJS_POINT3 *cp);
Float njDistancePL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2, NJS_LINE *l);
/* return TRUE when the lines a and b lie within about 12.8 degrees of
 * parallel, and FALSE otherwise */
Bool njIsParalellL2L(NJS_LINE *a, NJS_LINE *b);
/* return TRUE when the line l lies within about 1.4 degrees of parallel to
 * the plane pl, and FALSE otherwise */
Bool njIsParalellL2PL(NJS_LINE *l, NJS_PLANE *pl);
/* return TRUE when the planes pl1 and pl2 lie within about 12.8 degrees of
 * parallel, and FALSE otherwise */
Bool njIsParalellPL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2);
/* the fractional part of n, as modff gives it. n's integral part is left in
 * FracInt */
Float njFraction(Float n);
extern Float FracInt;
/* n rounded toward zero: floorf(|n|), negated for n below 0 */
Float njRoundOff(Float n);
/* return 1 when the spheres overlap, and 0 when they only touch or lie
 * apart */
Int njCollisionCheckSS(NJS_SPHERE *sphere1, NJS_SPHERE *sphere2);

void njSetMotionCallback(void (*func)(NJS_OBJECT *obj));

void njSimpleDrawModel(NJS_MODEL *model);
void njSimpleDrawObject(NJS_OBJECT *obj);
Sint32 njSimpleCalcModel(NJS_MODEL *model);
void njSimpleDrawModelSub(NJS_MODEL *model);
void njSimpleDrawObjectSub(NJS_OBJECT *obj);
void njSimpleAction(NJS_ACTION *action, Float frame);
void njSimpleDrawMotion(NJS_OBJECT *obj, NJS_MOTION *motion, Float frame);
void njSimpleDrawShapeMotion(NJS_OBJECT *obj, NJS_MOTION *motion,
                             NJS_MOTION *shape, Float frame);
void njSimpleActionOld(NJS_ACTION *action, Float frame);
void njSimpleDrawMotionOld(NJS_OBJECT *obj, NJS_MOTION *motion, Float frame);
void njSimpleDrawShapeMotionOld(NJS_OBJECT *obj, NJS_MOTION *motion,
                                NJS_MOTION *shape, Float frame);
void njSimpleActionLink(NJS_ACTION_LINK *actionlink, Float rate);
void njSimpleDrawMotionLink(NJS_OBJECT *object, NJS_MOTION_LINK *motionlink,
                            Float rate);
void njSimpleDrawShapeMotionLink(NJS_OBJECT *object,
                                 NJS_MOTION_LINK *motionlink,
                                 NJS_MOTION_LINK *shapelink, Float rate);
void njSimpleActionLinkOld(NJS_ACTION_LINK *actionlink, Float rate);
void njSimpleDrawMotionLinkOld(NJS_OBJECT *object, NJS_MOTION_LINK *motionlink,
                               Float rate);
void njSimpleDrawShapeMotionLinkOld(NJS_OBJECT *object,
                                    NJS_MOTION_LINK *motionlink,
                                    NJS_MOTION_LINK *shapelink, Float rate);
/* copy the current vertex context's header words and the vertex buffer's list
 * write pointers to Ninja's own. the njStart functions and njEndVertex work on
 * that copy. njSetkmPointer writes it back. while _nj_control_3d_flag_ has bit
 * 0x4000 set, each of the two calls swaps the translucent and punch-through
 * lists' pointers. the bit must not change between them, or each list is left
 * with the other's pointer */
void njGetkmPointer(void);
void njSetkmPointer(void);
/* Ninja's end-of-render callback for Kamui. its argument goes unread */
/* NOLINTNEXTLINE(clang-diagnostic-deprecated-non-prototype) */
void njSetEORflag();
/* color modes for njSetkmColorMode, between njGetkmPointer and njSetkmPointer.
 * COLOR_MODE_OPAQUE and COLOR_MODE_TRANS are Gouraud-shaded polygons for the
 * opaque and the translucent list. COLOR_MODE_TEXTURE, COLOR_MODE_INTENSITY and
 * COLOR_MODE_OFFSET add to either */
#define COLOR_MODE_OPAQUE 0x00080002
#define COLOR_MODE_TRANS 0x02100002
#define COLOR_MODE_TEXTURE 0x00000008
/* each vertex carries an intensity, which scales the header's face color */
#define COLOR_MODE_INTENSITY 0x00000020
/* each vertex carries an offset color, for specular light */
#define COLOR_MODE_OFFSET 0x00000004
#define COLOR_MODE_GOURAUD 0x00000002
/* set the header words for color mode mode, and make mode the current
 * context's color mode. mode's low byte and its bit 25 replace the control
 * word's. bit 25 is the bit of PCW_LIST that makes the opaque list, 0, the
 * translucent one, 2. mode's TSP_ALPHA and TSP_IGNORE_ALPHA bits replace the
 * TSP word's. _nj_control_3d_flag_ decides PCW_SHADOW, whatever mode holds.
 * NJD_CONTROL_3D_SHADOW sets it. NJD_CONTROL_3D_SHADOW_OPAQUE sets it for a
 * mode without bit 25 or TSP_ALPHA. otherwise it is cleared */
void njSetkmColorMode(Uint32 mode);
/* each njStart function sends a polygon header to the end of its list. it
 * returns the store queue address for the first vertex. the list's write
 * pointer moves only at njEndVertex */
void *njStartVertexNonTexOpaque(void);
void *njStartVertexNonTexTrans(void);
void *njStartVertexTexOpaque(void);
void *njStartVertexTexTrans(void);
/* an Intens header carries the four floats at color as its face color. an
 * IntensH header also carries the four at offset as its offset color */
void *njStartVertexNonTexOpaqueIntens(Float *color);
void *njStartVertexNonTexTransIntens(Float *color);
void *njStartVertexTexOpaqueIntens(Float *color);
void *njStartVertexTexTransIntens(Float *color);
void *njStartVertexTexOpaqueIntensH(Float *color, Float *offset);
void *njStartVertexTexTransIntensH(Float *color, Float *offset);
/* move the open list's write pointer to vertex, the store queue address past
 * the last vertex written */
void njEndVertex(Uint32 *vertex);
/* select texture n of the current texture list for the headers that follow. the
 * header words change only when its global index or palette bank differs from
 * the last selection's. it returns the texture's format, the high half of its
 * surface's Type */
Sint32 njSetkmTextureNum(Uint32 n);
/* replace the TSP word's blend factors and texture flip, clamp, filter,
 * supersample and mipmap settings with attr's. njkmTexture.c's MATERIAL_TSP
 * masks them */
void njSetkmModelAttr(Uint32 attr);

/* the color modes of untextured Gouraud-shaded polygons with floating-point
 * colors, for the opaque and the translucent list. njSetColorMode and
 * njSetkmColorMode take them */
#define NJD_COLOR_MODE_NORMAL 0x00080012
#define NJD_COLOR_MODE_NORMAL_TRANS 0x02100012

void njDrawModel(NJS_MODEL *model);
void njDrawObject(NJS_OBJECT *obj);
void njDrawMotion(NJS_OBJECT *obj, NJS_MOTION *motion, Float frame);
void njAction(NJS_ACTION *action, Float frame);
void njDrawShapeMotion(NJS_OBJECT *obj, NJS_MOTION *motion, NJS_MOTION *shape,
                       Float frame);
void njDrawMotionOld(NJS_OBJECT *obj, NJS_MOTION *motion, Float frame);
void njActionOld(NJS_ACTION *action, Float frame);
void njDrawShapeMotionOld(NJS_OBJECT *obj, NJS_MOTION *motion,
                          NJS_MOTION *shape, Float frame);
void njEasyDrawModel(NJS_MODEL *model);
void njEasyDrawObject(NJS_OBJECT *obj);
void njEasyDrawMotion(NJS_OBJECT *obj, NJS_MOTION *motion, Float frame);
void njEasyAction(NJS_ACTION *action, Float frame);
void njEasyDrawShapeMotion(NJS_OBJECT *obj, NJS_MOTION *motion,
                           NJS_MOTION *shape, Float frame);
Int njFarClipping(NJS_POINT3COL *p, Int n);
Int njNearClipping(NJS_POINT3COL *in, Int n, NJS_POINT3COL *out, Uint32 attr);
Int njNearClippingLine(NJS_POINT3COL *in, NJS_POINT3COL *out, Uint32 attr);
void njtri_filled(Int n, NJS_POINT3COL *p, Float **vertex);
void njtri_filled_with_tex(Int n, NJS_POINT3COL *p, Float **vertex);
void njtri_wiredpoly(Int n, NJS_POINT3COL *p, Float **vertex);
void njtri_wiredpoly_with_tex(Int n, NJS_POINT3COL *p, Float **vertex);
void njGetDrawMotion(NJS_OBJECT *object, NJS_MOTION *motion,
                     NJS_MOTION_DATA *data, Float frame);
void njGetAction(NJS_ACTION *action, NJS_MOTION_DATA *data, Float frame);
/* set the view, as njSetCamera does, from a copy of camera that motion moves
 * to frame. njCameraAction and njCameraActionOld take camera and motion from
 * caction. a null motion, or a frame not below its nbFrame, sets no view.
 *
 * the factors of a camera motion's record, in NJS_MOTION's order:
 * - NJD_MTYPE_POS_0, the copy's position, by the motion's interpolation;
 * - NJD_MTYPE_TARGET_3, a point the copy turns to look at;
 * - NJD_MTYPE_VEC_3, the vector from the position to that point, read only
 *   without NJD_MTYPE_TARGET_3;
 * - NJD_MTYPE_ROLL_6, an angle njRollCameraInterest rolls the copy by. the Old
 *   forms keep the copy's roll, and the others set it to 0 first;
 * - NJD_MTYPE_ANGLE_7, the copy's angle of view.
 * every factor but the position is interpolated linearly. these functions step
 * over the factors of NJD_MTYPE_ANG_1 and NJD_MTYPE_SCL_2. they also step over
 * those of the light bits njCameraMotion.c defines, from NJD_MTYPE_RGB_8 up.
 *
 * njCameraAction and njCameraActionOld take a record of one to five factors.
 * njCameraMotion and njCameraMotionOld take one of one to four. a record of
 * another count sets no view */
void njCameraAction(NJS_CACTION *caction, Float frame);
void njCameraMotion(NJS_CAMERA *camera, NJS_MOTION *motion, Float frame);
void njCameraActionOld(NJS_CACTION *caction, Float frame);
void njCameraMotionOld(NJS_CAMERA *camera, NJS_MOTION *motion, Float frame);
void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr);
void njDrawTriangle3D(NJS_POINT3COL *p, Int n, Uint32 attr);
/* draw the polygon of p's n points through the current matrix. NJD_FILL in
 * attr fills it, and otherwise it is outlined. p->col gives the points'
 * colors, or white where it is null. NJD_USE_TEXTURE textures the polygon
 * with the current texture, at p->tex's u and v over 256. p->tex must then
 * not be null. NJD_TRANSPARENT draws it in the translucent list. nothing is
 * drawn where a point lies past _nj_far_clip_. a polygon with a point at
 * _nj_near_clip_ or nearer is clipped there. n must be from 1 to 32, and at
 * least 3 for a filled polygon that is clipped */
/* @bug with NJD_USE_TEXTURE, a null p->col makes only the first point white.
 * the second point takes its color from address 4, the third from 8, and so
 * on */
void njDrawPolygon3D(NJS_POINT3COL *p, Int n, Uint32 attr);
void njDrawLine2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr);
/* draw the polygon of p's n corners on the screen at priority pri. p->col
 * gives the corners' colors, and must not be null. NJD_FILL in attr fills the
 * polygon, and otherwise it is outlined. a filled polygon may have at most 32
 * corners. NJD_USE_TEXTURE textures it with the current texture, at p->tex's
 * u and v over 256. NJD_TRANSPARENT draws it in the translucent list. its
 * vertices take a 1 / z of -1 / pri for pri below -1, and of 1 otherwise */
void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr);
/* draw frame n of sp's texture animation on the screen, with no clip test. the
 * frame's center lies at sp->p.x and sp->p.y, in pixels, and sp->sx and sp->sy
 * scale it. its corners take a 1 / z of -1 / pri for pri below -1, and of 1
 * otherwise. NJD_SPRITE_ALPHA in attr draws it in the translucent list.
 * NJD_SPRITE_COLOR colors it with _nj_constant_material_ in place of white.
 * NJD_SPRITE_HFLIP flips its texture left to right, and NJD_SPRITE_VFLIP top to
 * bottom. NJD_SPRITE_ANGLE turns it by sp->ang about its center.
 * NJD_SPRITE_SCALE in attr changes nothing. sp->tlist is left the current
 * texture list, and the frame's texture the current texture */
void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr);
/* draw frame n of sp's texture animation at sp->p, through the current
 * matrix. under NJD_SPRITE_SCALE in attr, the frame faces the screen. nothing
 * is then drawn where sp->p lies past _nj_far_clip_ or nearer than
 * _nj_near_clip_. without the flag, the frame lies in the plane z = sp->p.z,
 * and is clipped at _nj_near_clip_. nothing is then drawn where all four
 * corners lie past _nj_far_clip_. either way, nothing is drawn where all four
 * corners lie past one edge of _nj_2d_clip_. sp->sx, sp->sy and the other
 * flags act as in njDrawSprite2D, and so does the texture left current */
void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr);
/* draw polygon's count vertices as one strip of Gouraud-shaded triangles. the
 * strip goes to the translucent list when trans is nonzero, and else to the
 * opaque. count must be at least 1 */
void njDrawPolygon(NJS_POLYGON_VTX *polygon, Int count, Int trans);
/* njDrawPolygon's strip, with flag as its trans, mapped with the texture whose
 * global index is tex */
void njDrawTexture(NJS_TEXTURE_VTX *polygon, Int count, Int tex, Int flag);
/* njDrawTexture, with tex the index of a record of the texture record list */
void njDrawTextureMemList(NJS_TEXTURE_VTX *polygon, Int count, Int tex,
                          Int flag);

void njFogEnable(void);
void njFogDisable(void);
void njSetFogColor(Uint32 c);
void njSetFogDensity(Uint32 density);
Uint32 njGenerateFogDensity(Float f);
#define FOG_DENSITY_65536 0x8010
void njGenerateFogTable(NJS_FOG_TABLE fog);
void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f);
void njSetFogTable(NJS_FOG_TABLE fog);
void njExecuteFade(Float f);
void njSetFadeColor(Uint32 c);
void njFadeEnable(void);
/* turn fog off in the current vertex context */
void njFadeDisable(void);

/* size Kamui's vertex buffer, in words for each list. op and om are the opaque
 * polygons and modifiers. tp and tm are the translucent ones, and pt the
 * punch-through polygons.
 *
 * the first of op, tp and pt that is negative, in that order, makes its list
 * unbuffered. that list takes 100 words, and Kamui gets
 * KM_CONFIGFLAG_ENABLE_2V_LATENCY. a negative size after it is kept as it is,
 * and summed into the buffer's size.
 *
 * the buffer comes from syMalloc unless njSetVertexBuffer gave one. Kamui gets
 * no buffer when the given one is too small. the call waits for a vertical
 * blank with interrupts masked */
void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt);
/* call func at each vertical blank, in place of the function last set. a null
 * func only removes that one. njInitSystem forgets the last function's handler
 * without removing it from the chain */
void njSetVSyncFunction(void (*func)(void));
/* end the frame: start its render, flip the frame buffers and serve the
 * peripherals. once any render has ended since njInitSystem or njChangeSystem,
 * the call waits first. it waits until the last render ends, for about 272 ms
 * at most. if the wait doesn't run out, njSetEORFunction's function runs */
void njWaitVSync(void);
/* make addr the buffer through which the texture loads read a file's texels. it
 * holds size bytes, rounded down to whole 2048-byte sectors */
void njInitTextureBuffer(Sint8 *addr, Uint32 size);
void njInitTexture(NJS_TEXMEMLIST *addr, Uint32 n);
/* set _nj_user_globalIndex to globalIndex. the search for a texture's global
 * index, where it has none, starts there and counts down to the first index no
 * record holds. the top 16 indexes are reserved, so a globalIndex of
 * 0xfffffff0 or more sets 0xffffffef instead */
void njInitTextureGlobalIndex(Uint32 globalIndex);
void njExitTexture(void);
/* free every texture's video memory, and every record in use without a cache
 * copy. a loaded record that keeps its cache copy stays, with a user count
 * of 0. _nj_current_texture becomes -1 */
void njReleaseTextureAll(void);
/* compact video memory, and set the TSP and texture words of each loaded
 * record among the n at addr again. where Kamui moves a texture, each record
 * of its global index takes the new surface from the record that owns it.
 * _nj_current_texture and _nj_current_ctx_ stay as they were. so where Kamui
 * moves the current texture, the context's texture word keeps its old
 * address. njSetTextureNum of that texture then changes nothing */
/* @bug a record before the owner in addr keeps the moved texture's old
 * address in its texture word */
void njGarbageTexture(NJS_TEXMEMLIST *addr, Uint32 n);
NJS_TEXERRSTAT *njGetTextureErrStat(void);
/* njCalcTexture's flags. under NJD_TEXMEM_FREESIZE njCalcTexture returns the
 * free texture memory, and under NJD_TEXMEM_MAXSIZE the free memory
 * njInitVertexBuffer last recorded. under any other flag it returns the largest
 * free block */
#define NJD_TEXMEM_FREESIZE 0
#define NJD_TEXMEM_MAXSIZE 2
Uint32 njCalcTexture(Uint32 flag);
/* make path the prefix the texture loads put before a file's name, with
 * nothing between them. it is copied unchecked into _nj_current_texture_path,
 * so it must fit that array's 256 bytes with its NUL */
void njSetTexturePath(const char *path);
Sint32 njSetTexture(NJS_TEXLIST *texlist);
/* make texture n of the current texture list the current texture, and return
 * 1. n is not checked. the texture must be loaded, as its name's texaddr is
 * taken as its record's address. while the texture's global index and palette
 * bank are the current ones, it changes nothing. otherwise the current vertex
 * context takes the record's TSP_UV_SIZE bits and texture word, through
 * kmSetVertexRenderState */
Sint32 njSetTextureNum(Uint32 n);
void njSetTextureMemorySize(Uint32 size);
/* load each texture of texlist in turn with njLoadTextureLN, after clearing
 * _nj_texerr_. it returns 1, or -1 for a texlist of no textures, with
 * _nj_texerr_.texerr NJD_TEXERR_OTHER. the first texture that fails ends the
 * load, and it returns -1 with that texture's index in _nj_texerr_.n */
Sint32 njLoadTexture(NJS_TEXLIST *texlist);
/* release every texture of texlist. it returns 1, or -1 if a release fails,
 * with the last failure's index in _nj_texerr_.n */
Sint32 njReleaseTexture(NJS_TEXLIST *texlist);
Sint32 njReleaseTextureNum(Uint32 n);
/* the texture cache: a buffer in main memory that holds copies of textures'
 * texels */
void njInitCacheTextureBuffer(Sint8 *addr, Uint32 size);
/* free every texture's cache copy, and every record in use left with no cache
 * copy or video memory */
void njReleaseCacheTextureAll(void);
#define PVM_NAME_SIZE 28
void njSetPvmTextureList(NJS_TEXLIST *texlist, NJS_TEXNAME *texname,
                         char *filename, Sint32 size);
Sint32 njLoadTexturePvmFile(const char *filename, NJS_TEXLIST *texlist);
Sint32 njLoadTexturePvmMemory(Uint8 *addr, NJS_TEXLIST *texlist);
/* a texture's format: its texels' color format under NJD_TEXFMT_COLOR_MASK, and
 * its type under NJD_TEXFMT_TYPE_MASK */
#define NJD_TEXFMT_ARGB_1555 0x00
#define NJD_TEXFMT_RGB_565 0x01
#define NJD_TEXFMT_ARGB_4444 0x02
#define NJD_TEXFMT_BUMP 0x04
#define NJD_TEXFMT_ARGB_8888 0x06
#define NJD_TEXFMT_TWIDDLED 0x0100
#define NJD_TEXFMT_PALETTIZE4 0x0500
#define NJD_TEXFMT_PALETTIZE4_MM 0x0600
#define NJD_TEXFMT_PALETTIZE8 0x0700
#define NJD_TEXFMT_PALETTIZE8_MM 0x0800
#define NJD_TEXFMT_RECTANGLE 0x0900
#define NJD_TEXFMT_ABGR 0x0e00
#define NJD_TEXFMT_ABGR_MM 0x0f00
#define NJD_TEXFMT_COLOR_MASK 0xff
#define NJD_TEXFMT_TYPE_MASK 0xff00
/* where an NJS_TEXNAME's texture loads. neither bit selects video memory,
 * NJD_TEXATTR_CACHE the texture cache and NJD_TEXATTR_BOTH both. the two bits
 * together select nothing */
#define NJD_TEXATTR_CACHE 0x80000000
#define NJD_TEXATTR_BOTH 0x20000000
#define NJD_TEXATTR_READAREA_MASK (NJD_TEXATTR_CACHE | NJD_TEXATTR_BOTH)
#define NJD_TEXATTR_TYPE_MEMORY 0x40000000
/* the NJS_TEXNAME's texaddr holds the texture's global index. under
 * NJD_TEXATTR_PALGLOBALINDEX, its palette bank lies above the index */
#define NJD_TEXATTR_PALGLOBALINDEX 0x01000000
#define NJD_TEXATTR_GLOBALINDEX 0x00800000
#define NJD_TEXATTR_AUTOMIPMAP 0x00400000
/* a name after the first shares the texture of the name before it. the bank
 * bits of its own texaddr give its palette bank */
#define NJD_TEXATTR_TEXCONTINUE 0x00010000
#define NJD_TEXBANK_SHIFT 26
#define NJD_TEXBANK_MASK 0xfc000000
#define NJD_TEXPALGLOBAL_MASK 0x03ffffff
/* point info->texaddr at the texels at tex, which are not copied. set the
 * surface's nWidth and nHeight to width and height. set its Type to type, an
 * NJD_TEXFMT_ value, shifted up by TEXSURFACE_FORMAT_SHIFT. Type's low half,
 * the KM_SURFACETYPE_ value, becomes 0. the surface's other fields keep their
 * values */
void njSetTextureInfo(NJS_TEXINFO *info, Uint16 *tex, Sint32 type, Sint32 width,
                      Sint32 height);
void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex,
                      Uint32 attr);

/* a texture cache block of at least size bytes, or null when no free block is
 * that large. njCacheTextureFree frees one */
void *njCacheTextureMalloc(Uint32 size);
void njCacheTextureFree(void *addr);
/* the index in list of the first record with globalIndex, or -1 */
Sint32 njSearchTexList(NJS_TEXMEMLIST *list, Uint32 n, Uint32 globalIndex);
/* free a record. when it was the last in use, _nj_tex_count drops past the free
 * records before it */
void njFreeTexMemList(NJS_TEXMEMLIST *tex);
/* fill a free record and store its address at *handle. texaddr holds TEXMEM_
 * flags. with no record free, the one past the list's end is filled */
void njEntryTexMemList(Uint32 *handle, NJS_TEXINFO *info, Uint32 globalIndex,
                       Uint32 texaddr, Uint32 bank);
/* the index in list of the first record with globalIndex and bank, or -1 */
Sint32 njSearchTexList3(NJS_TEXMEMLIST *list, Uint32 n, Uint32 globalIndex,
                        Uint32 bank);
/* for each record with globalIndex, set flag in texaddr and make addr its
 * texels' address. under TEXMEM_LOADED it also sets the record's TSP and
 * texture words. under NJ_TEXLIST_111 it then adds 1 to the record's count of
 * users. otherwise it sets the count to 1, and sets the palette bank again */
void njSetFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr);
/* the texture info of the record njEntryTexMemList would fill next. globalIndex
 * goes unread */
NJS_TEXINFO *njTexMemList(Uint32 globalIndex);
Sint32 njCheckPaletteType(Uint32 type); /* 1 for a palettized type, else 0 */
void njInitTextureErrStat(void); /* reset _nj_texerr_ to no error */
/* open filename to read from its start. it returns 0, or -2 with
 * NJD_TEXERR_FILEOPEN in _nj_texerr_ when the file can't be opened or sized. a
 * file that can't be sized stays open */
Sint32 njTexFopen(const char *filename);
void njTexFclose(void);
/* read size bytes at the read position into buf, and move the position past
 * them. it returns 1, or -1 with _nj_texerr_ set. a size of 0, a read past the
 * file's end and a failed seek or read all fail */
Sint32 njTexFread(void *buf, Uint32 size);
/* move the read position by offset for GDD_SEEK_CUR, or to offset for
 * GDD_SEEK_SET. GDD_SEEK_END moves it to offset bytes before the file's end.
 * any other type leaves it */
void njTexFseek(Sint32 offset, Sint32 type);
Sint32 njCreateTextureSurface(NJS_TEXSURFACE *surface, Sint32 width,
                              Sint32 height, Sint32 type);
Sint32 njSetTexInfo(Sint32 *type, Sint32 width, Sint32 height, Sint32 bit,
                    Sint32 cn);
/* load the open file's texture into a new surface, a buffer at a time through
 * _nj_texture_buffer_st. the rest of its chunk is skipped. a failed read
 * frees the surface */
Sint32 njLoadTexMemFromFile(NJS_TEXNAME *texname, NJS_TEXINFO *info);
/* read the open file's texture into a new texture cache block, and store the
 * block's address in info->texaddr. a failed read leaves the block allocated */
Sint32 njLoadCacheFromFile(NJS_TEXNAME *texname, NJS_TEXINFO *info);
Sint32 njLoadTexMemFromMemory(NJS_TEXNAME *texname, NJS_TEXINFO *info);
Sint32 njLoadTexMemFromCache(NJS_TEXNAME *texname, NJS_TEXINFO *info);
Sint32 njGetInfoMemory(NJS_TEXINFO *info);
/* make info->texsurface a surface in video memory for the open file's next
 * PVRT chunk, stepping over chunks of other names. *size takes the chunk's
 * bytes after its size word. under NJD_TEXATTR_AUTOMIPMAP in attr, a type of
 * exactly NJD_TEXFMT_ABGR becomes NJD_TEXFMT_ABGR_MM. it returns 1, or -1
 * where njTexFread fails. it returns -NJD_TEXERR_HEADER for a width or height
 * outside the powers of 2 from 8 to 1024, and -NJD_TEXERR_SURFACE for a
 * surface that can't be made. for either of those two, _nj_texerr_.texerr
 * holds its NJD_TEXERR_ code */
Sint32 njGetSurfacePvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size);
/* describe the open file's next PVRT chunk in info->texsurface as
 * njGetSurfacePvr does, but take no video memory. the surface is filled as
 * far as fSurfaceFlags, and none of its three addresses is set. it returns
 * as njGetSurfacePvr does */
Sint32 njGetInfoPvr(NJS_TEXINFO *info, Uint32 attr, Sint32 *size);
Sint32 njTexDownloadMipMap(void *tex, NJS_TEXINFO *info);
Sint32 njTexDownloadCache(void *tex, NJS_TEXINFO *info);
/* build path from the texture path and name, and return 1. extension is
 * appended unless name's last four characters, in upper case, are extension.
 * name must be at least four characters long */
#ifdef NJ_TEXTURE_EXPLICIT_EXTENSION
Sint32 njCheckFileName(char *path, char *name, const char *extension);
#else
Sint32 njCheckFileName(char *path, char *name);
#endif
Sint32 njGetFileGlobalIndex(NJS_TEXNAME *texname);
Sint32 njGetFileTexType(void);
extern char fileext[][5];
/* the sector buffer njTexFread reads through */
extern Sint8 _nj_file_buffer[2048];
/* the buffer textures load through, and its size in bytes, rounded down to
 * whole 2048-byte sectors */
extern Sint8 *_nj_texture_buffer_st;
extern Uint32 _nj_texture_buffer_max_size;
/* load texture n of texlist into a texture record, and make the name's texaddr
 * the record's address. under NJD_TEXATTR_TYPE_MEMORY the texture is in
 * memory, and the name's filename points to its NJS_TEXINFO. otherwise its
 * file is read. it returns 1, or -1 when the load fails */
Sint32 njLoadTextureLN(NJS_TEXLIST *texlist, Uint32 n);
/* drop one user of the texture whose record texaddr points to. the last user's
 * drop frees its video memory, and the record too unless the texture cache
 * holds the texels. a record in use with texels in neither is freed. it returns
 * 1, or -1 with NJD_TEXERR_OTHER for a free record or one whose texels only the
 * cache holds */
Sint32 njReleaseTextureLN(Uint32 texaddr);
/* set a record's TSP and texture words from its surface and its palette bank,
 * replacing both. the TSP word holds only the width and height codes */
void njSetTextureParam(NJS_TEXMEMLIST *tex);
/* make the n records at addr the texture record list, every one free */
void njInitTexMemList(NJS_TEXMEMLIST *addr, Uint32 n);
void njSetPaletteBankLN(NJS_TEXMEMLIST *tex, Sint32 bank);
void njSetPaletteBank(Uint32 bank);
void strupr(char *s);
#define NJD_TEXPALETTE_16BPP 16
#define NJD_TEXPALETTE_32BPP 32
void njSetPaletteBankNum(Uint32 n, Sint32 bank);
void njSetPaletteBankNumG(Uint32 globalIndex, Sint32 bank);
void njSetPaletteMode(Uint32 mode);
Uint32 njGetPaletteMode(void);
void njSetPaletteData(Sint32 offset, Sint32 count, void *data);
void njGetPaletteData(Sint32 offset, Sint32 count, void *data);
Sint32 njLoadPaletteFile(const char *filename, NJS_TEXPALETTE *pl);
/* set the background plane's colors at three of the screen's corners. col1 is
 * the top left, col2 the top right and col3 the bottom left */
void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3);
void njSetBorderColor(Uint32 color);
/* render into texture n of the current texture list, or into the one with
 * globalIndex. the pixel clip is the texture's size for the render, and the
 * frame's again after it. njSetRenderWidth sets Kamui's stride width */
void njRenderTextureNum(Uint32 n);
void njRenderTextureNumG(Uint32 globalIndex);
void njSetRenderWidth(Uint32 nWidth);
/* read a frame buffer into buffer, then write it at bmp as a 24-bit BMP. a
 * null bmp stops after the read */
/* @bug the read takes _nj_framebuffer_surface0_ where its TextureSize, a size
 * in bytes, equals Kamui's FBStartAddr[0], a frame buffer's offset in video
 * memory. otherwise it takes _nj_framebuffer_surface1_ */
/* @bug the BMP's file header gives the file's size as the pixels' size alone,
 * without the two headers' bytes */
void njFrameBufferBmp(char *bmp, char *buffer);
#define NJD_TEXTUREFILTER_POINT_SAMPLE 0
#define NJD_TEXTUREFILTER_BILINEAR 1
#define NJD_TEXTUREFILTER_TRILINEAR 2
void njTextureFilterMode(Int mode);
/* njTextureClampMode's modes, then njTextureFlipMode's */
#define NJD_TEXTURECLAMP_NOCLAMP 0
#define NJD_TEXTURECLAMP_CLAMP_V 1
#define NJD_TEXTURECLAMP_CLAMP_U 2
#define NJD_TEXTURECLAMP_CLAMP_UV 3
#define NJD_TEXTUREFLIP_NOFLIP 0
#define NJD_TEXTUREFLIP_FLIP_V 1
#define NJD_TEXTUREFLIP_FLIP_U 2
#define NJD_TEXTUREFLIP_FLIP_UV 3
void njTextureClampMode(Int mode);
void njTextureFlipMode(Int mode);
void njColorBlendingMode(Int target, Int mode);
void njSuperSampleMode(Int mode);
/* njPolygonCullingMode's modes. NJD_POLYGON_CULLINGSMALL culls a polygon
 * smaller than njPolygonCullingSize's size */
#define NJD_POLYGON_NOCULLING 0
#define NJD_POLYGON_CULLINGSMALL 1
#define NJD_POLYGON_CULLINGACW 2
#define NJD_POLYGON_CULLINGCW 3
void njPolygonCullingMode(Int mode);
void njPolygonCullingSize(Float size);
/* njTextureShadingMode's modes */
#define NJD_TEX_SHADING_MODE_MODULATE 0
#define NJD_TEX_SHADING_MODE_DECALALPHA 1
#define NJD_TEX_SHADING_MODE_MODULATEALPHA 2
#define NJD_TEX_SHADING_MODE_DECAL 3

/* copy num elements from src to dst: bytes, 16-bit elements and 32-bit
 * elements. each copies an element before it tests num, so num must be at least
 * 1 */
void njMemCopy(void *dst, const void *src, Sint32 num);
void njMemCopy2(void *dst, const void *src, Sint32 num);
void njMemCopy4(void *dst, const void *src, Sint32 num);

extern NJS_MATRIX _unit_matrix_;
extern Float _nj_far_clip_;
extern NJS_MATRIX *_nj_current_matrix_ptr_;
/* a copy of the matrix stack's base, which njClearMatrix and njSetCamera
 * write */
extern NJS_MATRIX _nj_view_matrix_;
extern NJS_SCREEN _nj_screen_;
extern Int _nj_frame_mode_;
extern Int _nj_frame_size_w;
extern Int _nj_frame_size_h;
extern Float _nj_near_clip_;
extern Float _nj_scr_aspect_x_;
extern Float _nj_scr_aspect_y_;
extern Uint32 _nj_control_3d_flag_;
extern NJS_VERTEX_BUF *_nj_vertex_buf_;
extern Int _nj_vertex_num_;
extern Int _nj_calc_vertex_;
extern Int _nj_calc_polygon_;
extern Int _nj_draw_polygon_;
extern Uint32 _nj_constant_attr_and_;
extern Uint32 _nj_constant_attr_or_;
extern NJS_ARGB _nj_constant_material_;
extern Uint32 _nj_vsync_count_;
extern Float _nj_depth_near_;
extern Float _nj_depth_far_;
extern Float _nj_depth_range_;
extern Int _nj_depth_enable_;
/* njInitMatrix's flag. while it is set, njCalcVector and njCalcVectors scale
 * their results to unit length */
extern Int _nj_matrix_flag_;
extern NJS_TEXLIST *_nj_current_texlist;
extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
/* the index after the last texture record in use */
extern Sint32 _nj_tex_count;
extern Uint32 _nj_current_texture;
extern Uint32 _nj_current_texture_bank;
extern char _nj_current_texture_path[256];
extern Uint32 _nj_tex_max_free_size;
extern Uint32 _nj_user_globalIndex;
extern NJS_TEXERRSTAT _nj_texerr_;
/* an empty surface. a texture's record takes it when its file won't open or its
 * headers won't read */
extern NJS_TEXSURFACE _nj_tex_err_surface;
/* the Kamui vertex context Ninja draws with */
extern struct tagKMVERTEXCONTEXT *_nj_current_ctx_;
extern NJS_LIGHT_MATERIAL _nj_light_material_;
/* the lights njCreateLight has created, and the indices of those a model is lit
 * by. njLightSystemInit empties both */
extern struct nj_light_control _nj_light_control_;
extern struct nj_light_queue _nj_light_queue_;
void njLightSystemInit(void);
/* the timer's count when njWaitVSync was last entered, and when its flip
 * returned */
extern Uint32 _nj_wait_vsync_in_;
extern Uint32 _nj_wait_vsync_out_;
/* 1 from the start of a render until Kamui reports its end. njWaitVSync waits
 * on it */
extern volatile Int _nj_eor_flag_;
/* the display mode njInitSystem took, and the vsync count last set */
extern Int _nj_display_mode_;
extern Int _nj_waitvsync_count;
/* corners of the 2D clip rectangle in pixels. the rectangle covers the
 * screen or, under NJD_CLIP_INSIDE, the tiles selected by njUserClipping */
extern NJS_POINT2 _nj_2d_clip_[2];
/* the list sizes njInitVertexBuffer took, in words, and their total */
extern Uint32 _nj_vertex_buffer_op_;
extern Uint32 _nj_vertex_buffer_om_;
extern Uint32 _nj_vertex_buffer_tp_;
extern Uint32 _nj_vertex_buffer_tm_;
extern Uint32 _nj_vertex_buffer_pt_;
extern Uint32 _nj_vertex_buffer_size_;
/* the bytes of texture memory Kamui is set up with, which
 * njSetTextureMemorySize sets */
extern Uint32 _nj_texture_memory_size;
/* njSetVertexBuffer's buffer, by its uncached address, and its size in bytes */
extern Uint32 *_nj_usr_vertex_buffer_ptr_;
extern Uint32 _nj_usr_vertex_buffer_size_;
/* what Kamui's callbacks report, each reset by njInitSystem and
 * njChangeSystem. _nj_render_flag_ is reset to 0, and becomes 1 when a render
 * ends. _nj_eov_flag_ is reset to 1, and becomes 0 at the end of the vertices.
 * _nj_fatal_err_callback_ is reset to 0, and takes a fatal error's argument */
extern volatile Int _nj_render_flag_;
extern volatile Int _nj_eov_flag_;
extern volatile Int _nj_fatal_err_callback_;
/* njSetEORFunction's function, which njWaitVSync calls when its wait for the
 * last render doesn't run out */
extern void (*_nj_eor_function_)(void);
extern void (*_nj_motion_callback_)(NJS_OBJECT *obj);
/* the motion a draw is evaluating, and its shape motion */
extern struct nj_motion_info _nj_motion_data_info_;
extern struct nj_motion_info _nj_shape_data_info_;
extern void (*_nj_motion_data_func_)(NJS_OBJECT *obj);
extern void (*_nj_shape_data_func_)(NJS_OBJECT *obj);
extern void (*_nj_motion_data_func_table_[5])(NJS_OBJECT *obj);
extern void (*_nj_shape_data_func_table_[4])(NJS_OBJECT *obj);
extern void (*_nj_motion_translate_)(NJS_OBJECT *obj);
extern void (*_nj_motion_rotate_)(NJS_OBJECT *obj);
extern void (*_nj_motion_scale_)(NJS_OBJECT *obj);
extern void (*_nj_motion_shape_)(NJS_OBJECT *obj);
extern void (*_nj_shape_int_func_table_[2])(NJS_OBJECT *obj);
extern void (*_nj_draw_model_sub_)(NJS_MODEL *model);
/* the interpolations a node's steps call for float and for angle keys. each
 * writes a factor's three values at the motion's frame into out. it works
 * from key index toward the next key. nb is the key count, and the key after
 * the last is the first */
extern void (*_nj_motion_int_f_func_)(NJS_MKEY_F *keys, Uint32 index, Uint32 nb,
                                      Float *out);
extern void (*_nj_motion_int_f_func_table_[2])(NJS_MKEY_F *keys, Uint32 index,
                                               Uint32 nb, Float *out);
extern void (*_nj_motion_int_a_func_)(NJS_MKEY_A *keys, Uint32 index, Uint32 nb,
                                      Angle *out);
extern void (*_nj_motion_int_a_func_table_[2])(NJS_MKEY_A *keys, Uint32 index,
                                               Uint32 nb, Angle *out);
extern void (*_nj_motion_int_a_func_table_old_[2])(NJS_MKEY_A *keys,
                                                   Uint32 index, Uint32 nb,
                                                   Angle *out);
/* which of a node's shape factors have keys: its points', its normals', or
 * both */
enum { SHAPE_POINTS = 1, SHAPE_NORMALS = 2, SHAPE_BOTH = 3 };
/* the motion's factor count, type and interpolation, and the shape motion's. an
 * interpolation is 0 where inp_fn's NJD_MTYPE_MASK bits are 0, for linear, and
 * 1 otherwise */
extern Uint16 _nj_mot_data_cnt_;
extern Uint16 _nj_mot_data_type_;
extern Uint16 _nj_mot_spline_cnt_;
extern Uint16 _nj_mot_shape_data_cnt_;
extern Uint16 _nj_mot_shape_data_type_;
extern Uint16 _nj_mot_shape_spline_cnt_;
/* where a shape motion builds a model's morphed vertex list */
extern Float *_nj_shape_buf_;
void njMotionIntTranslate(NJS_OBJECT *obj);
void njMotionIntScale(NJS_OBJECT *obj);
void njMotionIntRotateXYZ(NJS_OBJECT *obj);
void njMotionIntRotateZXY(NJS_OBJECT *obj);
void njMotionObjTranslate(NJS_OBJECT *obj);
void njMotionObjRotateXYZ(NJS_OBJECT *obj);
void njMotionObjRotateZXY(NJS_OBJECT *obj);
void njMotionObjScale(NJS_OBJECT *obj);
extern Float *_nj_mot_pos_buf_ptr_;
extern Angle *_nj_mot_ang_buf_ptr_;
extern Float *_nj_mot_scl_buf_ptr_;
void njGetMotionIntTranslate(NJS_OBJECT *obj);
void njGetMotionIntScale(NJS_OBJECT *obj);
void njGetMotionIntRotate(NJS_OBJECT *obj);
void njGetMotionObjTranslate(NJS_OBJECT *obj);
void njGetMotionObjRotate(NJS_OBJECT *obj);
void njGetMotionObjScale(NJS_OBJECT *obj);
extern Uint16 _nj_mot_current_data_;
extern Float _nj_mot_current_frame_;
extern struct nj_motlink_data_info _nj_motlink_data_info_[2];
extern struct nj_motlink_data_info _nj_shapelink_data_info_[2];
extern Uint16 _nj_motlink_data_cnt_[2];
extern Uint16 _nj_motlink_data_type_[2];
extern Uint16 _nj_motlink_shape_data_cnt_[2];
extern Uint16 _nj_motlink_shape_data_type_[2];
extern void (*_nj_motlink_data_func_[2])(NJS_OBJECT *object);
extern void (*_nj_motlink_data_func_table_[5])(NJS_OBJECT *object);
extern void (*_nj_motion_translate_data_[2])(NJS_OBJECT *object);
extern void (*_nj_motion_rotate_data_[2])(NJS_OBJECT *object);
extern void (*_nj_motion_scale_data_[2])(NJS_OBJECT *object);
extern void (*_nj_shapelink_data_func_[2])(NJS_OBJECT *object);
extern void (*_nj_shapelink_data_func_table_[4])(NJS_OBJECT *object);
extern void (*_nj_motion_shape_data_[2])(NJS_OBJECT *object);
extern void (*_nj_shapelink_int_func_table[2])(NJS_OBJECT *object);
void njMotionIntTranslateData(NJS_OBJECT *object);
void njMotionIntRotateData(NJS_OBJECT *object);
void njMotionIntScaleData(NJS_OBJECT *object);
void njMotionObjTranslateData(NJS_OBJECT *object);
void njMotionObjRotateData(NJS_OBJECT *object);
void njMotionObjScaleData(NJS_OBJECT *object);
extern void (*_nj_motlink_int_f_func_table_[2])(NJS_MKEY_F *keys, Uint32 index,
                                                Uint32 nb, Float *out);
extern void (*_nj_motlink_int_a_func_table_[2])(NJS_MKEY_A *keys, Uint32 index,
                                                Uint32 nb, Angle *out);
extern void (*_nj_int_f_func_)(Float *values, Float *out, Float rate);
extern void (*_nj_int_a_func_)(Angle *values, Angle *out, Float rate);
extern void (*_nj_int_f_func_table_[2])(Float *values, Float *out, Float rate);
extern void (*_nj_int_a_func_table_[2])(Angle *values, Angle *out, Float rate);
extern void (*_nj_rotate_func_)(NJS_MATRIX *m, Angle angx, Angle angy,
                                Angle angz);
extern Uint16 _nj_pos_int_flag_;
extern Uint16 _nj_ang_int_flag_;
extern Uint16 _nj_scl_int_flag_;
extern Uint16 _nj_pnt_int_flag_;
extern Uint16 _nj_nml_int_flag_;
extern Float _nj_motion_link_pos_[12];
extern Float _nj_motion_link_scl_[12];
extern Angle _nj_motion_link_ang_[12];
extern NJS_POINT3 *_nj_shape_link_point_[4];
extern NJS_VECTOR *_nj_shape_link_normal_[4];
void njMakeMotionLink(void);
void njMakeShapeLink(NJS_OBJECT *object);
#ifndef NONMATCHING
/* the first 16 Floats of the Easy draws' light buffer. njGlobal.c defines the
 * rest, the light count first, as objects of their own right after it.
 * njInitGlobal reaches them through this name */
extern Float _nj_cnk_easy_multilight_buffer_[16];
#endif
/* the two frame buffers' surfaces, which njInitSystem gives Kamui */
extern NJS_TEXSURFACE _nj_framebuffer_surface0_;
extern NJS_TEXSURFACE _nj_framebuffer_surface1_;
/* do nothing. the sprite draws keep no state to set up */
void njInitSprite(void);

#define NJD_TEXMEM_MAXBLOCK 1
#define NJD_TEXMEMFLAG_TEXMEM 0x00000002
#define NJD_TEXMEMFLAG_PALSRC 0x00000008
#define NJD_CONTROL_3D_CNK_BLEND_MODE 0x00010000
#define FOG_TABLE_SIZE 128

typedef struct {
    NJS_POINT3 v[8];
} NJS_BOX;

/* a capsule: the points within r of the segment from c1 to c2 */
typedef struct {
    NJS_POINT3 c1;
    NJS_POINT3 c2;
    Float r;
} NJS_CAPSULE;

typedef struct {
    Float *pos;
    Float *vect;
    Angle *roll;
    Angle *ang;
} NJS_CMOTION_DATA;

typedef struct direct_head NJS_DIRECT_HEAD;

void njGetBoxMinMax(NJS_BOX *hull, NJS_POINT3 *min, NJS_POINT3 *max);
void njGetCapsuleMinMax(NJS_CAPSULE *hull, NJS_POINT3 *min, NJS_POINT3 *max);
Int njCollisionCheckBB(NJS_BOX *h1, NJS_BOX *h2);
Int njCollisionCheckBC(NJS_BOX *h1, NJS_CAPSULE *h2);
Int njCollisionCheckBS(NJS_BOX *h1, NJS_SPHERE *h2);
/* return 1 when the capsules h1 and h2 overlap, and 0 when they only touch or
 * lie apart. the test is approximate. for axes more than about 12.8 degrees
 * from parallel, it can miss an overlap. nearer parallel, it can err either
 * way. each capsule's c1 and c2 must differ */
Int njCollisionCheckCC(NJS_CAPSULE *h1, NJS_CAPSULE *h2);
/* return 1 when the sphere h1 and the capsule h2 overlap, and 0 when they only
 * touch or lie apart. the capsule's c1 and c2 must differ */
Int njCollisionCheckSC(NJS_SPHERE *h1, NJS_CAPSULE *h2);
/* return 1 when the box from min_h1 to max_h1 overlaps the box from min_h2 to
 * max_h2, and 0 otherwise. boxes that only touch don't overlap */
Int njCheckBBox(NJS_POINT3 *min_h1, NJS_POINT3 *max_h1, NJS_POINT3 *min_h2,
                NJS_POINT3 *max_h2);
void njRenderStart(void);
Uint32 njGetTextureNumG(void);
/* njTexFread, apart from a read that ends at the file's end. the part of such a
 * read the sector buffer doesn't hold goes straight into buf as whole sectors.
 * buf must then have room for up to GDD_FS_SCTSIZE - 1 bytes past size. it
 * returns 1 even when that sector read fails. it leaves the read position at
 * the end of the last sector, at or past the file's end */
Sint32 njTexFread2(void *buf, Uint32 size);
/* copy num 32-byte blocks from src to dst. num must be above 0. src must be
 * 8-byte aligned, and dst 32-byte aligned. dst must not lie above src and
 * below src + 32 * num */
void njMemCopy32(void *dst, const void *src, Sint32 num);
void *njReadBinary(Sint8 *wbuff, Uint32 *fpos, Uint32 *ptype);
/* store XMTRX in the current slot and make the next slot current. XMTRX and
 * the new slot are left as they were. it returns TRUE. with _nj_stack_size_
 * at _nj_max_stack_size_ or more, it returns FALSE and changes nothing */
Bool njPushMatrixEx(void);
/* drop one matrix from the stack and load XMTRX from the slot that is then
 * current. it returns TRUE. with _nj_stack_size_ at 1 or less, it returns
 * FALSE and changes nothing */
Bool njPopMatrixEx(void);
/* translate the current matrix by *v, as njTranslate does for a null m */
void njTranslateEx(NJS_VECTOR *v);
/* rotate the current matrix, in XMTRX, by the angles about x, y and z in
 * ang[0] to ang[2]. lv above 0 rotates as njRotateZXY does, and any other lv
 * as njRotateXYZ does */
void njRotateEx(Angle *ang, Sint32 lv);
/* scale the current matrix, in XMTRX, by v's x, y and z, as njScale does for a
 * null m */
void njScaleEx(NJS_VECTOR *v);
/* njCalcPoint for the num points at ps, into pd. a num of 0 or less does
 * nothing. pd may be ps */
void njCalcPoints(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd, Int num);
Float njRoundUp(Float n);
/* make c a camera at the origin that looks down -z, with roll 0. lx and ly
 * are the unit x and y axes. its angle of view is 60 degrees, rounded down.
 * its n_clip is -1, and its f_clip -60000 */
void njInitCamera(NJS_CAMERA *c);
void njPointCameraInterest(NJS_CAMERA *c, Float x, Float y, Float z);
void njMirror(NJS_MATRIX *m, NJS_PLANE *pl);
Float njDistancePL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2, NJS_LINE *l);
void njGetCameraMotion(NJS_CAMERA *camera, NJS_MOTION *motion,
                       NJS_CMOTION_DATA *data, Float frame);
void njGetPlaneNormal(NJS_POINT3 *p, NJS_VECTOR *v);
void njCardinalSpline(Float *idata, Float *odata, NJS_SPLINE *attr,
                      Float frame);
void njOverhauserSpline(Float *idata, Float *odata, NJS_SPLINE *attr,
                        Float frame);
void njCubicBezierSpline(Float *idata, Float *odata, NJS_SPLINE *attr,
                         Float frame);
void njSetDirectLight(Float x, Float y, Float z);
void njSetDirectLightIntensity(Float inten, Float ambient);
void njSetDirectLightColor(Float r, Float g, Float b);
void njCnkSetEasyLightIntensity(Float inten, Float ambient);
void njCnkSetEasyLightColor(Float r, Float g, Float b);
void njCnkSetSimpleLightIntensity(Float inten, Float ambient);
void njCnkSetSimpleLightColor(Float r, Float g, Float b);
void njCnkSetAmbient(Float r, Float g, Float b);

extern NJS_MATRIX *_nj_base_matrix_ptr_;
extern Int _nj_stack_size_;
extern Int _nj_max_stack_size_;
extern NJS_MATRIX _nj_unit_matrix_;

#if defined(DREAMCAST) && defined(NONMATCHING)
/* the Dreamcast port's SH4ZAM inlines of the matrix and math functions above */
#include <ninja_zam.h>
#endif

#endif
