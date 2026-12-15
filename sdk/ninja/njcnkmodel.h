#ifndef NJCNKMODEL_H
#define NJCNKMODEL_H

#include <machine.h>
#include "ninja/njcnkmotion.h"

#define NJD_TINYOFF 8
#define NJD_MATOFF 16
#define NJD_VERTOFF 32
#define NJD_VOLOFF 56
#define NJD_STRIPOFF 64
#define NJD_CB_BA 1
#define NJD_CB_DA 2
#define NJD_CB_EXP 3
#define NJD_CB_CP 4
#define NJD_CB_DP 5
#define NJD_CV_SH 32
#define NJD_CV_VN_SH 33
#define NJD_CV 34
#define NJD_CV_D8 35
#define NJD_CV_UF 36
#define NJD_CV_NF 37
#define NJD_CV_S5 38
#define NJD_CV_S4 39
#define NJD_CV_IN 40
#define NJD_CV_VN 41
#define NJD_CV_VN_D8 42
#define NJD_CV_VN_UF 43
#define NJD_CV_VN_NF 44
#define NJD_CV_VN_S5 45
#define NJD_CV_VN_S4 46
#define NJD_CV_VN_IN 47
#define NJD_CV_VNX 48
#define NJD_CV_VNX_D8 49
#define NJD_CV_VNX_UF 50
#define NJD_CO_P3 56
#define NJD_CS 64
#define NJD_CS_UVN 65
#define NJD_CS_UVH 66
#define NJD_CS_VN 67
#define NJD_CS_UVN_VN 68
#define NJD_CS_UVH_VN 69
#define NJD_CS_D8 70
#define NJD_CS_UVN_D8 71
#define NJD_CS_UVH_D8 72
#define NJD_CE 255
/* a strip's flags, the high byte of its chunk's header */
#define IGNORE_LIGHT 1
#define IGNORE_SPECULAR 2
#define IGNORE_AMBIENT 4
#define USE_ALPHA 8
#define FLAT_SHADE 0x20
#define ENV_MAP 0x40
/* bits of a vertex chunk's header. CONTINUED marks a chunk that continues the
 * vertices of the chunks before it, another model's included. such a chunk
 * keeps the clip counts they left. once CONTINUED is cleared, PASS_BITS holds
 * an NJD_CV_VN_NF chunk's pass, where LAST_PASS is pass 2 */
#define CONTINUED 0x8000
#define PASS_BITS 0xff00
#define LAST_PASS 0x200
/* the Sint16 a component of a bump texture's axes takes for 1 */
#define AXIS_UNIT 32767.0F
#define NJD_CONTROL_3D_CNK_CONSTANT_ATTR 0x800
#define NJD_CONTROL_3D_TRANS_MODIFIER 0x2000
#define NJD_EVAL_CLIP 0x100
#define UNIT_TRANSFORM                                                         \
    (NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG | NJD_EVAL_UNIT_SCL)

/* SQ_ADDRESS(p) is the store queue address that writes p. it keeps p's low 26
 * bits, SQ_OFFSET, in the queue's area at SQ_BASE. QACR0 and QACR1 supply the
 * bits above them. they must hold SQ_AREA(p), p's bits 26 to 28 in their bits
 * 2 to 4 */
#define QACR0 (*(Uint32 *)0xff000038)
#define QACR1 (*(Uint32 *)0xff00003c)
#define SQ_BASE 0xe0000000
#define SQ_OFFSET 0x03ffffff
#define SQ_ADDRESS(p) ((void *)(((Uint32)(p) & SQ_OFFSET) | SQ_BASE))
#define SQ_AREA(p) (((Uint32)(p) >> 24) & 0x1c)

typedef struct {
    Int count;
    Sint16 *data;
    void *destination;
    void *queue;
    Float scale_x, scale_y;
    Float cx, cy;
} ChunkVertexArgs;

typedef struct {
    Float x, y, ooz, z;
} ModifierVertex;

Int njCnkModVertex(ChunkVertexArgs *args);
Uint32 *njCnkModPolygon(Sint16 *list, ModifierVertex *vertices, Uint32 count,
                        Uint32 *sq);
/* send the header for a modifier volume's last triangle to store queue
 * address sq. it returns the address after the header. the volume's triangles
 * before the last follow njStartModifier's header */
void *njEndModifier(Uint32 *sq);

/* read the colors of the material chunk whose body is at data. set the blend
 * mode by attr. attr's low byte less NJD_MATOFF says which colors the body
 * holds. bit 0 marks a diffuse, bit 1 an ambient and bit 2 a specular. each is
 * one packed ARGB word, in that order. each goes to its output as four Floats
 * from 0 to 1, unless that output is null. under
 * NJD_CONTROL_3D_CONSTANT_MATERIAL, diffuse takes _nj_constant_material_ in
 * place of a diffuse word, and must not be null. under
 * NJD_CONTROL_3D_OFFSET_MATERIAL, diffuse takes the word's color plus
 * _nj_constant_material_ */
void njCnkSetMaterial(Uint32 attr, Uint32 *data, NJS_ARGB *diffuse,
                      NJS_ARGB *ambient, NJS_ARGB *specular);

#endif
