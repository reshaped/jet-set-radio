#include <ninja.h>
#include "ninja/njltpower.h"

/* a queued light's calculator, which adds the light to the colors being lit */
typedef void (*ChunkLightFunc)(NJS_LIGHT *light);

Int _nj_ignore_specular_flag_ = 0;
Int _nj_ignore_ambient_flag_ = 0;
ChunkLightFunc _nj_chunk_rgb_lt_func_[NJD_LIGHT_MAX] = {0};
NJS_ARGB _nj_chunk_light_ambient_ = {0.0F, 0.2F, 0.2F, 0.2F};

/* what njCalculateChunkLights is lighting, for the calculators */
NJS_ARGB *_nj_ptr_chunk_rgb_lt_argb_; /* the diffuse, then the specular */
NJS_POINT3 *_nj_ptr_chunk_rgb_lt_pnt_; /* the point */
NJS_VECTOR *_nj_ptr_chunk_rgb_lt_nml_; /* the point's normal */
/* entry i of _nj_chunk_rgb_lt_func_, _nj_ptr_chunk_rgb_lt_ and
 * _nj_light_clip_flag_ belongs to entry i of _nj_light_queue_. they are its
 * calculator, its light, and whether njGetChunkLightDistance clipped it */
NJS_LIGHT *_nj_ptr_chunk_rgb_lt_[NJD_LIGHT_MAX];
Int _nj_light_clip_flag_[NJD_LIGHT_MAX];
/* the r, g and b a point's diffuse starts from, which
 * njCalcChunkLightMaterials sets */
NJS_ARGB _nj_chunk_light_calc_ambient_;

/* clang-format off */
#pragma inline_asm(njChunkLightPower)
Float njChunkLightPower(Float value, Int step)
{
        LIGHT_POWER
}
/* clang-format on */

/* the calculator of an NJD_SPEC_DIR light. a light's ltcal holds the values
 * Ninja derives from its settings. njCalcChunkLightMaterials sets ltcal.mdif
 * and ltcal.mspc to the light's diffuse and specular times
 * _nj_light_material_'s.
 *
 * c is the dot product of the normal and ltcal.lvctr, negated. a c of 0 or
 * less adds nothing. the diffuse's r, g and b gain c times ltcal.mdif's. with
 * _nj_ignore_specular_flag_ set, that is all. otherwise s is
 * njChunkLightPower(c * c, ltcal.exp). the specular's r, g and b gain s times
 * ltcal.mspc's, and the diffuse's alpha gains s times ltcal.mspc.a */
/* clang-format off */
#pragma inline_asm(njChunkDirectLight)
void njChunkDirectLight(NJS_LIGHT *light)
{
; byte offsets of NJS_LIGHT fields, each named LT_ and the field's name. an
; _RGB name is a color's r, with its g and b after it. the bodies below use
; these equates and the macros LOAD3, STORE3 and ADD_RGB
LT_PNT:         .EQU    64
LT_VCTR:        .EQU    76
LT_STAT:        .EQU    88
LT_NRR:         .EQU    104
LT_FRR:         .EQU    108
LT_COSI:        .EQU    112
LT_COSE:        .EQU    116
LT_IDEV:        .EQU    120
LT_ODEV:        .EQU    124
LT_EXP:         .EQU    136
LT_RESERVE:     .EQU    140             ; in ltcal, not the reserve at 92
LT_LPNT:        .EQU    144
LT_LVCTR:       .EQU    156
LT_DIF_RGB:     .EQU    216             ; ltcal.dif.r, then its g and b
LT_SPC:         .EQU    228
LT_MDIF_RGB:    .EQU    264             ; ltcal.mdif.r, then its g and b
LT_MSPC:        .EQU    276
LT_LSRC:        .EQU    292
; attr.lsrc's bits, which ninja.h names NJD_SPOT_LIGHT, NJD_SPEC_DIR and
; NJD_SPEC_POINT
LSRC_SPOT_LIGHT: .EQU   8
LSRC_SPEC_DIR:  .EQU    16
LSRC_SPEC_POINT: .EQU   32
; byte offsets of NJS_LIGHT_MATERIAL fields
MAT_DIFFUSE:    .EQU    16
MAT_DIFFUSE_RGB: .EQU   20              ; diffuse.r, then its g and b
MAT_SPECULAR_RGB: .EQU  36              ; specular.r, then its g and b
MAT_EXPONENT:   .EQU    48
; an NJS_ARGB's bytes, and the byte offset of its r
ARGB_SIZE:      .EQU    16
ARGB_R:         .EQU    4
; an NJS_VECTOR's bytes, and the byte offsets of its y and z
VEC_SIZE:       .EQU    12
VEC_Y:          .EQU    4
VEC_Z:          .EQU    8
; an NJS_MATRIX's floats
MATRIX_FLOATS:  .EQU    16

        .MACRO      LOAD3 base,x,y,z
        FMOV.S      @\base+,\x
        FMOV.S      @\base+,\y
        FMOV.S      @\base+,\z
        .ENDM

        .MACRO      STORE3 base,x,y,z
        FMOV.S      \z,@-\base
        FMOV.S      \y,@-\base
        FMOV.S      \x,@-\base
        .ENDM

        .MACRO      ADD_RGB r,g,b,red,green,blue
        FMAC        FR0,\r,\red
        FMAC        FR0,\g,\green
        FMAC        FR0,\b,\blue
        .ENDM

        MOV.L       ?normal,R3
        MOV.W       ?direction,R1
        MOV.L       @R3,R3
        ADD         R4,R1
        LOAD3       R1,FR0,FR1,FR2
        FLDI0       FR3
        LOAD3       R3,FR4,FR5,FR6
        FLDI0       FR7
        FIPR        FV4,FV0
        FLDI0       FR1
        FNEG        FR3
        FCMP/GT     FR1,FR3
        BF          ?done
        FMOV        FR3,FR0
        MOV.W       ?diffuse,R2
        ADD         R4,R2
        FMOV.S      @R2+,FR4
        MOV.L       ?output,R1
        FMOV.S      @R2+,FR5
        MOV.L       @R1,R1
        ADD         #ARGB_R,R1
        FMOV.S      @R2+,FR6
        LOAD3       R1,FR7,FR8,FR9
        ADD_RGB     FR4,FR5,FR6,FR7,FR8,FR9
        MOV.L       ?skip_specular,R3
        FMOV.S      FR9,@-R1
        MOV.L       @R3,R3
        FMOV.S      FR8,@-R1
        FMOV.S      FR7,@-R1
        TST         R3,R3
        BF          ?done
        FMUL        FR0,FR0
        STS.L       PR,@-R15
        MOV.L       ?power,R3
        MOV.L       R4,@-R15
        MOV.W       ?exponent,R2
        ADD         R2,R4
        MOV.L       @R4,R4
        FMOV        FR0,FR4
        JSR         @R3
        NOP
        MOV.L       ?output,R1
        MOV.L       @R15+,R4
        MOV.L       @R1,R1
        MOV.W       ?specular,R2
        LDS.L       @R15+,PR
        ADD         R4,R2
        MOV         R1,R3
        LOAD3       R2,FR1,FR2,FR3
        ADD         #ARGB_SIZE+ARGB_R,R1
        FMOV.S      @R2+,FR4
        FMOV.S      @R3+,FR5
        LOAD3       R1,FR6,FR7,FR8
        FMAC        FR0,FR1,FR5
        ADD_RGB     FR2,FR3,FR4,FR6,FR7,FR8
        FMOV.S      FR5,@-R3
        STORE3      R1,FR6,FR7,FR8
?done:
        RTS
        NOP
?direction:
        .DATA.W     LT_LVCTR
?diffuse:
        .DATA.W     LT_MDIF_RGB
?exponent:
        .DATA.W     LT_EXP
?specular:
        .DATA.W     LT_MSPC
        .RES.W      1
?normal:
        .DATA.L     __nj_ptr_chunk_rgb_lt_nml_
?output:
        .DATA.L     __nj_ptr_chunk_rgb_lt_argb_
?skip_specular:
        .DATA.L     __nj_ignore_specular_flag_
?power:
        .DATA.L     _njChunkLightPower
}
/* clang-format on */

/* the calculator of every light but an NJD_SPEC_DIR, NJD_SPEC_POINT or
 * NJD_SPOT_LIGHT one. it adds nothing */
void njChunkDummyLight(NJS_LIGHT *light)
{
}

/* the calculator of an NJD_SPEC_POINT light. d is the vector from the point
 * to ltcal.lpnt, the light's position. c is the cosine of d's angle with the
 * normal. ltcal.nrr and ltcal.frr are the near and far ranges squared.
 *
 * the light adds nothing unless c is over 0 and d's squared length is under
 * ltcal.frr. f is 1 where that squared length is ltcal.nrr or less. elsewhere
 * f is ltcal.odev - ltcal.idev * |d|. njSetLightRange sets those two so that
 * f falls from 1 to 0 between the near and far ranges. the rest is
 * njChunkDirectLight's, but the diffuse gains by c * f, and s is multiplied
 * by f */
/* clang-format off */
#pragma inline_asm(njChunkPointLight)
void njChunkPointLight(NJS_LIGHT *light)
{
        MOV.W       ?position,R2
        MOV.L       ?point,R3
        ADD         R4,R2
        MOV.L       @R3,R3
        LOAD3       R2,FR0,FR1,FR2
        FLDI0       FR3
        LOAD3       R3,FR4,FR5,FR6
        FLDI0       FR7
        FSUB        FR4,FR0
        MOV.L       ?normal,R2
        FSUB        FR5,FR1
        MOV.L       @R2,R2
        FSUB        FR6,FR2
        LOAD3       R2,FR4,FR5,FR6
        FIPR        FV0,FV4
        FMOV        FR0,FR8
        FMOV        FR1,FR9
        FMOV        FR2,FR10
        FLDI0       FR11
        FIPR        FV0,FV8
        MOV.W       ?far_sq,R0
        FCMP/GT     FR3,FR7
        FMOV.S      @(R0,R4),FR1
        BF          ?done
        FCMP/GT     FR11,FR1
        BF          ?done
        FMOV        FR11,FR0
        FSRRA       FR0
        FLDI1       FR3
        MOV.W       ?near_sq,R0
        FMUL        FR0,FR7
        FMOV.S      @(R0,R4),FR2
        FCMP/GT     FR2,FR11
        BF          ?lit
        MOV.W       ?inv_range,R0
        FSQRT       FR11
        FMOV.S      @(R0,R4),FR0
        MOV.W       ?bias,R0
        FNEG        FR0
        FMOV.S      @(R0,R4),FR3
        FMAC        FR0,FR11,FR3
?lit:
        MOV.W       ?diffuse,R2
        FMOV        FR7,FR0
        ADD         R4,R2
        FMUL        FR3,FR0
        FMOV.S      @R2+,FR4
        MOV.L       ?output,R3
        FMOV.S      @R2+,FR5
        MOV.L       @R3,R3
        FMOV.S      @R2+,FR6
        ADD         #ARGB_R,R3
        FMOV.S      @R3+,FR8
        FMOV.S      @R3+,FR9
        FMAC        FR0,FR4,FR8
        FMOV.S      @R3+,FR10
        FMAC        FR0,FR5,FR9
        FMAC        FR0,FR6,FR10
        MOV.L       ?skip_specular,R5
        FMOV.S      FR10,@-R3
        MOV.L       @R5,R5
        FMOV.S      FR9,@-R3
        MOV         #0,R6
        FMOV.S      FR8,@-R3
        CMP/EQ      R6,R5
        BF          ?done
        STS.L       PR,@-R15
        FMUL        FR7,FR7
        MOV.L       R4,@-R15
        MOV.L       ?power,R1
        FMOV.S      FR3,@-R15
        MOV.W       ?exponent,R0
        FMOV        FR7,FR4
        JSR         @R1
        MOV.L       @(R0,R4),R4
        FMOV.S      @R15+,FR3
        MOV.L       @R15+,R4
        FMUL        FR3,FR0
        MOV.W       ?specular,R2
        LDS.L       @R15+,PR
        ADD         R4,R2
        MOV.L       ?output,R3
        FMOV.S      @R2+,FR1
        MOV.L       @R3,R3
        FMOV.S      @R2+,FR2
        MOV         R3,R5
        FMOV.S      @R2+,FR3
        FMOV.S      @R2+,FR4
        ADD         #ARGB_SIZE+ARGB_R,R3
        FMOV.S      @R5+,FR5
        FMOV.S      @R3+,FR6
        FMAC        FR0,FR1,FR5
        FMOV.S      @R3+,FR7
        FMAC        FR0,FR2,FR6
        FMOV.S      @R3+,FR8
        FMAC        FR0,FR3,FR7
        FMAC        FR0,FR4,FR8
        FMOV.S      FR5,@-R5
        STORE3      R3,FR6,FR7,FR8
?done:
        RTS
        NOP
?position:
        .DATA.W     LT_LPNT
?far_sq:
        .DATA.W     LT_FRR
?near_sq:
        .DATA.W     LT_NRR
?inv_range:
        .DATA.W     LT_IDEV
?bias:
        .DATA.W     LT_ODEV
?diffuse:
        .DATA.W     LT_MDIF_RGB
?exponent:
        .DATA.W     LT_EXP
?specular:
        .DATA.W     LT_MSPC
?point:
        .DATA.L     __nj_ptr_chunk_rgb_lt_pnt_
?normal:
        .DATA.L     __nj_ptr_chunk_rgb_lt_nml_
?output:
        .DATA.L     __nj_ptr_chunk_rgb_lt_argb_
?skip_specular:
        .DATA.L     __nj_ignore_specular_flag_
?power:
        .DATA.L     _njChunkLightPower
}
/* clang-format on */

/* the calculator of an NJD_SPOT_LIGHT light. v is the vector from ltcal.lpnt
 * to the point, and ltcal.lvctr is the cone's axis. a is the cosine of v's
 * angle with the axis. c is the cosine of the angle between -v and the
 * normal. ltcal.cosi and ltcal.cose are the squared cosines of the light's
 * inner and outer angles, iang and oang.
 *
 * the light adds nothing unless a and c are over 0 and v's squared length is
 * under ltcal.frr. it adds nothing outside the outer cone either, where a * a
 * is ltcal.cose or less. f is njChunkPointLight's, by v's length.
 *
 * the penumbra is where a * a is under ltcal.cosi. in it, f is also
 * multiplied by (oang - t) / (oang - iang). t is v's angle with the axis.
 * iang, oang and t are in 1/65536 turns. when iang equals oang, f is
 * unchanged.
 *
 * the diffuse's r, g and b gain c * f times ltcal.mdif's. s is
 * njChunkLightPower(a, ltcal.exp) * c * f, and the colors gain by s as in
 * njChunkDirectLight. unlike there, they gain by s even with
 * _nj_ignore_specular_flag_ set */
/* @bug in the penumbra the power's base is a * a, where in the rest of the
 * cone it is a. the body saves FR8, which holds a * a, across acosf, and
 * restores it to FR10, which held a */
/* clang-format off */
#pragma inline_asm(njChunkSpotLight)
void njChunkSpotLight(NJS_LIGHT *light)
{
        .IMPORT     _acosf
        STS.L       PR,@-R15
        MOV.W       ?position,R2
        MOV.L       ?point,R3
        ADD         R4,R2
        MOV.L       @R3,R3
        LOAD3       R2,FR4,FR5,FR6
        FLDI0       FR7
        FMOV.S      @R3+,FR0
        FMOV.S      @R3+,FR1
        FSUB        FR4,FR0
        FMOV.S      @R3+,FR2
        FLDI0       FR3
        MOV.W       ?direction,R2
        FSUB        FR5,FR1
        ADD         R4,R2
        FSUB        FR6,FR2
        FMOV.S      @R2+,FR4
        FMOV.S      @R2+,FR5
        MOV.L       ?normal,R3
        FMOV.S      @R2+,FR6
        MOV.L       @R3,R3
        FIPR        FV0,FV4
        LOAD3       R3,FR8,FR9,FR10
        FLDI0       FR11
        FIPR        FV0,FV8
        FMOV        FR7,FR10
        FNEG        FR11
        FMOV        FR0,FR4
        FMOV        FR1,FR5
        FMOV        FR2,FR6
        FLDI0       FR7
        FIPR        FV0,FV4
        MOV.W       ?far_sq,R0
        FCMP/GT     FR3,FR11
        BF          ?done
        FCMP/GT     FR3,FR10
        BF          ?done
        FMOV.S      @(R0,R4),FR9
        FCMP/GT     FR7,FR9
        BF          ?done
        FMOV        FR7,FR9
        FSRRA       FR7
        MOV.W       ?cos_outer_sq,R0
        FMOV.S      @(R0,R4),FR6
        FMUL        FR7,FR10
        FMOV        FR10,FR8
        FMUL        FR8,FR8
        FCMP/GT     FR6,FR8
        BF          ?done
        MOV.W       ?near_sq,R0
        FMUL        FR7,FR11
        FMOV.S      @(R0,R4),FR5
        FLDI1       FR6
        FCMP/GT     FR5,FR9
        BF          ?angular
        MOV.W       ?inv_range,R0
        FSQRT       FR9
        FMOV.S      @(R0,R4),FR0
        MOV.W       ?bias,R0
        FNEG        FR0
        FMOV.S      @(R0,R4),FR6
        FMAC        FR0,FR9,FR6
?angular:
        MOV.W       ?cos_inner_sq,R0
        FMUL        FR6,FR11
        FMOV.S      @(R0,R4),FR5
        FCMP/GT     FR8,FR5
        BF/S        ?lit
        FMOV        FR11,FR0
; ltcal.reserve holds attr.oang in its low word and attr.iang in its high
        MOV.W       ?angles,R0
        FMOV        FR3,FR4
        MOV.L       @(R0,R4),R3
        EXTU.W      R3,R2
        SHLR16      R3
        MOV         R2,R5
        SUB         R3,R2
        LDS         R2,FPUL
        FLDI0       FR1
        FLOAT       FPUL,FR9
        FCMP/EQ     FR9,FR1
        BT          ?lit
        MOV.L       ?acos,R3
        MOV.L       R4,@-R15
        FMOV.S      FR9,@-R15
        MOV.L       R5,@-R15
        FMOV.S      FR8,@-R15
        FMOV        FR10,FR4
        JSR         @R3
        FMOV.S      FR0,@-R15
        FMOV.S      @R15+,FR11
        MOVA        ?angle_scale,R0
        FMOV.S      @R15+,FR10
        FMOV.S      @R0,FR9
        MOV.L       @R15+,R5
        FMUL        FR9,FR0
        FMOV.S      @R15+,FR9
        MOV.L       @R15+,R4
        LDS         R5,FPUL
        FLOAT       FPUL,FR8
        FSUB        FR0,FR8
        FDIV        FR9,FR8
        FMUL        FR8,FR11
        FMOV        FR11,FR0
?lit:
        MOV.W       ?diffuse,R2
        MOV.L       R4,@-R15
        MOV.L       ?output,R3
        FMOV.S      FR0,@-R15
        ADD         R4,R2
        MOV.L       @R3,R3
        FMOV.S      @R2+,FR1
        ADD         #ARGB_R,R3
        FMOV.S      @R2+,FR2
        FMOV.S      @R2+,FR3
        LOAD3       R3,FR4,FR5,FR6
        ADD_RGB     FR3,FR2,FR1,FR6,FR5,FR4
        MOV.L       ?power,R1
        FMOV.S      FR6,@-R3
        FMOV.S      FR5,@-R3
        MOV.W       ?exponent,R0
        FMOV.S      FR4,@-R3
        MOV.L       @(R0,R4),R4
        JSR         @R1
        FMOV        FR10,FR4
        FMOV.S      @R15+,FR1
        MOV.W       ?specular,R2
        FMUL        FR1,FR0
        MOV.L       @R15+,R4
        MOV.L       ?output,R3
        ADD         R4,R2
        MOV.L       @R3,R3
        FMOV.S      @R2+,FR1
        MOV         R3,R5
        FMOV.S      @R2+,FR2
        ADD         #ARGB_SIZE+ARGB_R,R5
        FMOV.S      @R2+,FR3
        FMOV.S      @R2+,FR4
        FMOV.S      @R3+,FR5
        FMOV.S      @R5+,FR6
        FMAC        FR0,FR1,FR5
        FMOV.S      @R5+,FR7
        FMAC        FR0,FR2,FR6
        FMOV.S      @R5+,FR8
        FMAC        FR0,FR3,FR7
        FMOV.S      FR5,@-R3
        FMAC        FR0,FR4,FR8
        STORE3      R5,FR6,FR7,FR8
?done:
        LDS.L       @R15+,PR
        RTS
        NOP
?position:
        .DATA.W     LT_LPNT
?direction:
        .DATA.W     LT_LVCTR
?far_sq:
        .DATA.W     LT_FRR
?cos_outer_sq:
        .DATA.W     LT_COSE
?near_sq:
        .DATA.W     LT_NRR
?inv_range:
        .DATA.W     LT_IDEV
?bias:
        .DATA.W     LT_ODEV
?cos_inner_sq:
        .DATA.W     LT_COSI
?angles:
        .DATA.W     LT_RESERVE
?diffuse:
        .DATA.W     LT_MDIF_RGB
?exponent:
        .DATA.W     LT_EXP
?specular:
        .DATA.W     LT_MSPC
?point:
        .DATA.L     __nj_ptr_chunk_rgb_lt_pnt_
?normal:
        .DATA.L     __nj_ptr_chunk_rgb_lt_nml_
?acos:
        .DATA.L     _acosf
?output:
        .DATA.L     __nj_ptr_chunk_rgb_lt_argb_
?power:
        .DATA.L     _njChunkLightPower
?angle_scale:
        .FDATA.S    F'10430.380859375
}
/* clang-format on */

/* call each queued light's calculator on the light, last queued first. a
 * light whose _nj_light_clip_flag_ is set is skipped */
/* clang-format off */
#pragma inline_asm(njChunkLightLoop)
void njChunkLightLoop(void)
{
; the byte offset of count in _nj_light_queue_ and in _nj_light_control_
LIST_COUNT:     .EQU    128
        MOV.W       ?count,R0
        MOV.L       R8,@-R15
        STS.L       PR,@-R15
        MOV.L       ?queue,R3
        MOV.L       R9,@-R15
        MOV.L       @(R0,R3),R8
        MOV.L       R10,@-R15
        MOV.L       ?lights,R9
        MOV.L       R11,@-R15
        MOV.L       ?clips,R10
        MOV.L       ?dispatch,R11
?next:
        TST         R8,R8
        BT          ?done
        ADD         #-1,R8
        MOV         R10,R6
        MOV         R8,R3
        SHLL2       R3
        ADD         R3,R6
        MOV         #0,R2
        MOV.L       @R6,R6
        CMP/EQ      R2,R6
        BF          ?next
        MOV         R11,R7
        ADD         R3,R7
        ADD         R9,R3
        MOV.L       @R7,R2
        JSR         @R2
        MOV.L       @R3,R4
        BRA         ?next
        NOP
?count:
        .DATA.W     LIST_COUNT
        .RES.W      1
?queue:
        .DATA.L     __nj_light_queue_
?lights:
        .DATA.L     __nj_ptr_chunk_rgb_lt_
?clips:
        .DATA.L     __nj_light_clip_flag_
?dispatch:
        .DATA.L     __nj_chunk_rgb_lt_func_
?done:
        MOV.L       @R15+,R11
        MOV.L       @R15+,R10
        MOV.L       @R15+,R9
        LDS.L       @R15+,PR
        RTS
        MOV.L       @R15+,R8
}
/* clang-format on */

/* clang-format off */
#pragma inline_asm(njCalculateChunkLights)
void njCalculateChunkLights(NJS_ARGB *colors, NJS_POINT3 *point,
                            NJS_VECTOR *normal, Int reverse)
{
        .IMPORT     __nj_light_material_
        .IMPORT     __nj_depth_enable_
        .IMPORT     __nj_depth_near_
        .IMPORT     __nj_depth_far_
        .IMPORT     __nj_depth_range_
        STS.L       PR,@-R15
        MOV.L       ?normal,R1
        ADD         #-VEC_SIZE,R15
        MOV.L       R6,@R1
        MOV.L       ?position,R2
        MOV.L       R5,@R2
        MOV.L       ?output,R3
        MOV.L       @R2,R2
        MOV.L       R4,@R3
        FLDI0       FR1
        MOV.L       @R3,R3
        ADD         #2*ARGB_SIZE,R3
        STORE3      R3,FR1,FR1,FR1
        MOV.L       ?skip_ambient,R0
        ADD         #-4,R3
        MOV.L       @R0,R0
        CMP/EQ      #0,R0
        BT          ?ambient
        STORE3      R3,FR1,FR1,FR1
        BRA         ?orient
        FMOV.S      FR1,@-R3
        .RES.W      1
?normal:
        .DATA.L     __nj_ptr_chunk_rgb_lt_nml_
?position:
        .DATA.L     __nj_ptr_chunk_rgb_lt_pnt_
?output:
        .DATA.L     __nj_ptr_chunk_rgb_lt_argb_
?skip_ambient:
        .DATA.L     __nj_ignore_ambient_flag_
?ambient:
        MOV.L       ?ambient_color,R2
        ADD         #ARGB_R,R2
        LOAD3       R2,FR2,FR3,FR4
        STORE3      R3,FR2,FR3,FR4
        FMOV.S      FR1,@-R3
?orient:
        TST         R7,R7
        BT          ?accumulate
        MOV.L       ?normal_ptr,R2
        MOV.L       @R2,R3
        LOAD3       R3,FR1,FR2,FR3
        FNEG        FR1
        MOV         #VEC_Y,R0
        FNEG        FR2
        FMOV.S      FR1,@R15
        FMOV.S      FR2,@(R0,R15)
        FNEG        FR3
        ADD         #VEC_Z-VEC_Y,R0
        FMOV.S      FR3,@(R0,R15)
        MOV.L       R15,@R2
?accumulate:
        MOV.L       ?loop,R2
        JSR         @R2
        NOP
        MOV.L       ?material,R3
        MOV.W       ?diffuse_alpha,R0
        MOV.L       ?colors,R2
        FMOV.S      @(R0,R3),FR1
        MOV.L       @R2,R2
        MOV.L       ?depth_enabled,R3
        FMOV.S      @R2+,FR2
        MOV.L       @R3,R3
        FADD        FR2,FR1
        TST         R3,R3
        FMOV.S      FR1,@-R2
        BT          ?done
        MOV.L       ?point,R2
        MOV.L       @R2,R2
        MOV.L       ?near,R1
        ADD         #VEC_Z,R2
        FMOV.S      @R1,FR2
        FMOV.S      @R2,FR1
        FCMP/GT     FR2,FR1
        MOV.L       ?far,R2
        BF          ?done
        FMOV.S      @R2,FR3
        MOV.L       ?colors,R3
        FCMP/GT     FR1,FR3
        MOV.L       @R3,R3
        BF/S        ?clear
        FMOV.S      @R3+,FR4
        MOV.L       ?range,R1
        FSUB        FR2,FR1
        FMOV.S      @R1,FR0
        FLDI1       FR6
        FNEG        FR1
        FMAC        FR0,FR1,FR6
        BRA         ?store
        FMUL        FR6,FR4
?diffuse_alpha:
        .DATA.W     MAT_DIFFUSE
?ambient_color:
        .DATA.L     __nj_chunk_light_calc_ambient_
?normal_ptr:
        .DATA.L     __nj_ptr_chunk_rgb_lt_nml_
?loop:
        .DATA.L     _njChunkLightLoop
?material:
        .DATA.L     __nj_light_material_
?colors:
        .DATA.L     __nj_ptr_chunk_rgb_lt_argb_
?depth_enabled:
        .DATA.L     __nj_depth_enable_
?point:
        .DATA.L     __nj_ptr_chunk_rgb_lt_pnt_
?near:
        .DATA.L     __nj_depth_near_
?far:
        .DATA.L     __nj_depth_far_
?range:
        .DATA.L     __nj_depth_range_
?clear:
        FLDI0       FR4
?store:
        FMOV.S      FR4,@-R3
?done:
        ADD         #VEC_SIZE,R15
        LDS.L       @R15+,PR
        RTS
        NOP
}
/* clang-format on */

/* set each queued light's _nj_light_clip_flag_ for the sphere about point
 * whose radius is radius. only a light whose type has NJD_SPOT_LIGHT or
 * NJD_SPEC_POINT can be clipped. it is clipped when ltcal.lpnt lies
 * attr.frang + radius or more from point */
void njGetChunkLightDistance(NJS_POINT3 *point, Float radius)
{
    Int i;
    NJS_LIGHT *light;
    Float distance;

    i = _nj_light_queue_.count;
    while (i != 0) {
        i--;
        light = _nj_light_control_.light[_nj_light_queue_.light[i]];
        if (light->attr.lsrc & (NJD_SPOT_LIGHT | NJD_SPEC_POINT)) {
            Float d2;
            Float t;

            t = light->ltcal.lpnt.x - point->x;
            d2 = t * t;
            t = light->ltcal.lpnt.y - point->y;
            d2 += t * t;
            t = light->ltcal.lpnt.z - point->z;
            d2 += t * t;
            distance = njSqrt(d2);
            if (!(light->attr.frang + radius > distance)) {
                _nj_light_clip_flag_[i] = 1;
            } else {
                _nj_light_clip_flag_[i] = 0;
            }
        } else {
            _nj_light_clip_flag_[i] = 0;
        }
    }
}

/* set _nj_chunk_light_ambient_'s r, g and b. its alpha is left as it was */
/* clang-format off */
#pragma inline_asm(njCnkSetAmbient)
void njCnkSetAmbient(Float r, Float g, Float b)
{
        MOV.L       ?ambient,R1
        ADD         #ARGB_SIZE,R1
        FMOV.S      FR6,@-R1
        FMOV.S      FR5,@-R1
        RTS
        FMOV.S      FR4,@-R1
?ambient:
        .DATA.L     __nj_chunk_light_ambient_
}
/* clang-format on */

/* set _nj_chunk_light_calc_ambient_'s r, g and b to
 * _nj_chunk_light_ambient_'s times _nj_light_material_.ambient's. then set
 * four fields of each queued light's ltcal from the material.
 * - mdif's r, g and b become the material's diffuse times dif.
 * - mspc's r, g and b become the material's specular times spc, and mspc.a
 *   becomes spc.a.
 * - exp becomes the material's exponent, truncated.
 * - rate becomes 1 over cosi to the power exp names.
 *
 * rate is set only where the light's type has NJD_SPOT_LIGHT, NJD_SPEC_DIR
 * or NJD_SPEC_POINT */
/* clang-format off */
#pragma inline_asm(njCalcChunkLightMaterials)
void njCalcChunkLightMaterials(void)
{
        MOV.L       R8,@-R15
        MOV.L       ?queue,R1
        MOV.L       ?material,R2
        MOV.L       ?ambient,R4
        MOV.W       ?count,R0
        MOV.L       @(R0,R1),R8
        ADD         #ARGB_R,R4
        ADD         #ARGB_R,R2
        FMOV.S      @R4+,FR1
        FMOV.S      @R2+,FR4
        FMOV.S      @R4+,FR2
        FMUL        FR4,FR1
        FMOV.S      @R2+,FR5
        FMOV.S      @R4+,FR3
        FMUL        FR5,FR2
        FMOV.S      @R2+,FR6
        MOV.L       ?scaled,R5
        FMUL        FR6,FR3
        ADD         #ARGB_SIZE,R5
        STORE3      R5,FR1,FR2,FR3
        MOV.L       R9,@-R15
        TST         R8,R8
        BT          ?done
        MOV.L       ?control,R6
        ADD         #-ARGB_SIZE,R2
?next:
        ADD         #-1,R8
        MOV         R1,R3
        MOV         R8,R7
        SHLL2       R7
        ADD         R7,R3
        MOV.L       @R3,R9
        MOV.W       ?mat_diff,R0
        SHLL2       R9
        ADD         R6,R9
        MOV         R2,R3
        MOV.L       @R9,R9
        ADD         R0,R3
        LOAD3       R3,FR1,FR2,FR3
        MOV.W       ?light_diffuse,R0
        ADD         R9,R0
        LOAD3       R0,FR4,FR5,FR6
        FMUL        FR4,FR1
        FMUL        FR5,FR2
        FMUL        FR6,FR3
        MOV.W       ?diffuse_blue,R0
        ADD         R9,R0
        FMOV.S      FR3,@R0
        FMOV.S      FR2,@-R0
        FMOV.S      FR1,@-R0
        MOV.W       ?light_specular,R7
        ADD         R9,R7
        MOV.W       ?specular_blue,R6
        FMOV.S      @R7+,FR1
        ADD         R9,R6
        LOAD3       R7,FR2,FR3,FR4
        MOV.W       ?mat_spec,R0
        ADD         R2,R0
        LOAD3       R0,FR5,FR6,FR7
        FMUL        FR5,FR2
        FMUL        FR6,FR3
        FMUL        FR7,FR4
        FMOV.S      FR4,@R6
        STORE3      R6,FR1,FR2,FR3
        MOV.W       ?material_exp,R0
        FMOV.S      @(R0,R2),FR5
        FTRC        FR5,FPUL
        MOV.W       ?exponent,R0
        STS         FPUL,R7
        MOV.L       R7,@(R0,R9)
        MOV         #LSRC_SPOT_LIGHT,R1
        MOV.W       ?kind,R0
        MOV         #LSRC_SPEC_POINT,R2
        MOV.L       @(R0,R9),R7
        OR          R2,R1
        MOV         #LSRC_SPEC_DIR,R3
        OR          R3,R1
        TST         R7,R1
        BT          ?resume
        MOV.W       ?cos_inner_sq,R0
        MOV.L       ?power,R2
        FMOV.S      @(R0,R9),FR4
        STS.L       PR,@-R15
        MOV.W       ?exponent,R0
        JSR         @R2
        MOV.L       @(R0,R9),R4
        FLDI1       FR1
        LDS.L       @R15+,PR
        FDIV        FR0,FR1
        MOV.W       ?rate,R0
        FMOV.S      FR1,@(R0,R9)
?resume:
        MOV.L       ?queue,R1
        MOV.L       ?material,R2
        MOV.L       ?control,R6
        TST         R8,R8
        BT          ?done
        BRA         ?next
        NOP
?count:
?rate:
        .DATA.W     LIST_COUNT      ; ltcal.rate lies at this offset too
?mat_diff:
        .DATA.W     MAT_DIFFUSE_RGB
?light_diffuse:
        .DATA.W     LT_DIF_RGB
?diffuse_blue:
        .DATA.W     LT_MDIF_RGB+8
?light_specular:
        .DATA.W     LT_SPC
?specular_blue:
        .DATA.W     LT_MSPC+12
?mat_spec:
        .DATA.W     MAT_SPECULAR_RGB
?material_exp:
        .DATA.W     MAT_EXPONENT
?exponent:
        .DATA.W     LT_EXP
?kind:
        .DATA.W     LT_LSRC
?cos_inner_sq:
        .DATA.W     LT_COSI
?queue:
        .DATA.L     __nj_light_queue_
?material:
        .DATA.L     __nj_light_material_
?ambient:
        .DATA.L     __nj_chunk_light_ambient_
?scaled:
        .DATA.L     __nj_chunk_light_calc_ambient_
?control:
        .DATA.L     __nj_light_control_
?power:
        .DATA.L     _njChunkLightPower
?done:
        MOV.L       @R15+,R9
        RTS
        MOV.L       @R15+,R8
}
/* clang-format on */

/* set _nj_ignore_specular_flag_ to whether flags has IGNORE_SPECULAR, and
 * _nj_ignore_ambient_flag_ to whether it has IGNORE_AMBIENT */
/* clang-format off */
#pragma inline_asm(njCheckChunkLightMaterials)
void njCheckChunkLightMaterials(Int flags)
{
IGNORE_SPECULAR: .EQU   2
IGNORE_AMBIENT: .EQU    4
        MOV         #0,R3
        MOV.L       ?specular,R1
        MOV.L       ?ambient,R2
        MOV.L       R3,@R1
        MOV         #IGNORE_SPECULAR,R5
        MOV.L       R3,@R2
        AND         R4,R5
        MOV         #IGNORE_AMBIENT,R6
        TST         R5,R5
        MOV         #1,R3
        BT          ?check_ambient
        MOV.L       ?specular,R1
        MOV.L       R3,@R1
?check_ambient:
        AND         R4,R6
        TST         R6,R6
        BT          ?done
        MOV.L       ?ambient,R1
        MOV.L       R3,@R1
?done:
        RTS
        NOP
?specular:
        .DATA.L     __nj_ignore_specular_flag_
?ambient:
        .DATA.L     __nj_ignore_ambient_flag_
}
/* clang-format on */

/* queue each created light whose stat is 1, after the lights queued already.
 * the queue must have room for them. then, for each queued light:
 * - set its entry of _nj_ptr_chunk_rgb_lt_ to the light;
 * - set ltcal.lpnt and ltcal.lvctr to its pnt and vctr, transformed by its
 *   mtrx and then by _nj_view_matrix_;
 * - set its calculator to njChunkDirectLight, njChunkPointLight or
 *   njChunkSpotLight where its type is NJD_SPEC_DIR, NJD_SPEC_POINT or
 *   NJD_SPOT_LIGHT alone. any other type gets njChunkDummyLight.
 *
 * _nj_tmp_local_mtrx_ is the scratch for the two matrices' product */
/* clang-format off */
#pragma inline_asm(njSetChunkLightQueue)
void njSetChunkLightQueue(void)
{
        .IMPORT     __nj_view_matrix_
        .IMPORT     __nj_tmp_local_mtrx_
        .IMPORT     _njMultiMatrix
        .IMPORT     _njCalcPoint
        .IMPORT     _njCalcVector
        MOV.W       ?num_lights,R0
        MOV.L       ?lights,R3
        MOV         #0,R7
        MOV.L       @(R0,R3),R1
        MOV.L       R8,@-R15
        CMP/GT      R7,R1
        MOV         #0,R7
        MOV.L       R9,@-R15
        MOV         #1,R2
        STS.L       PR,@-R15
        MOV.L       ?queue,R4
        BT          ?scan
        BRA         ?done
        NOP
?num_lights:
        .DATA.W     LIST_COUNT
        .RES.W      1
?lights:
        .DATA.L     __nj_light_control_
?queue:
        .DATA.L     __nj_light_queue_
?scan:
        CMP/GE      R1,R7
        BT          ?begin
        MOV         R7,R6
        MOV.W       ?status,R0
        SHLL2       R6
        ADD         R3,R6
        MOV.L       @R6,R5
        ADD         R0,R5
        MOV.L       @R5,R5
        CMP/EQ      R5,R2
        BF          ?advance
        MOV.W       ?length,R0
        MOV.L       @(R0,R4),R5
        MOV         R5,R0
        SHLL2       R0
        ADD         #1,R5
        MOV.L       R7,@(R0,R4)
        MOV.W       ?length,R0
        MOV.L       R5,@(R0,R4)
?advance:
        BRA         ?scan
        ADD         #1,R7
?status:
        .DATA.W     LT_STAT
?length:
        .DATA.W     LIST_COUNT
?begin:
        MOV.W       ?count,R0
        MOV.L       ?indices,R1
        MOV.L       @(R0,R1),R8
?next:
        TST         R8,R8
        BT          ?done
        ADD         #-1,R8
        MOV.L       ?indices,R1
        MOV         R8,R7
        MOV.W       ?base,R0
        SHLL2       R7
        MOV.L       ?control,R2
        ADD         R7,R0
        MOV.L       @(R0,R1),R6
        MOV.W       ?base,R0
        SHLL2       R6
        MOV.L       ?pointers,R3
        ADD         R6,R0
        MOV.L       @(R0,R2),R9
        ADD         R7,R3
        MOV.L       R9,@R3
        MOV.L       ?view,R1
        MOV.L       ?work,R4
        MOV         #MATRIX_FLOATS,R3
?copy_matrix:
        MOV.L       @R1+,R0
        DT          R3
        MOV.L       R0,@R4
        BF/S        ?copy_matrix
        ADD         #4,R4
        MOV.L       ?multiply,R2
        MOV.W       ?base,R0
        MOV.L       ?work,R4
        MOV         R9,R5
        JSR         @R2
        ADD         R0,R5
        MOV.W       ?pnt,R0
        MOV.L       ?calc_point,R2
        MOV         R9,R5
        MOV.W       ?lpnt,R3
        ADD         R0,R5
        MOV.L       ?work,R4
        MOV         R9,R6
        JSR         @R2
        ADD         R3,R6
        MOV.W       ?vctr,R0
        MOV.L       ?calc_vector,R2
        MOV         R9,R5
        MOV.W       ?lvctr,R3
        ADD         R0,R5
        MOV         R9,R6
        MOV.L       ?work,R4
        JSR         @R2
        ADD         R3,R6
        MOV.W       ?kind,R0
        MOV         R8,R6
        MOV.L       @(R0,R9),R1
        MOV         #LSRC_SPEC_DIR,R2
        MOV.L       ?dispatch,R7
        CMP/EQ      R1,R2
        SHLL2       R6
        BF/S        ?check_point
        ADD         R6,R7
        MOV.L       ?direct,R3
        BRA         ?advance_light
        MOV.L       R3,@R7
?count:
        .DATA.W     LIST_COUNT
?base:
        .DATA.W     0
?pnt:
        .DATA.W     LT_PNT
?lpnt:
        .DATA.W     LT_LPNT
?vctr:
        .DATA.W     LT_VCTR
?lvctr:
        .DATA.W     LT_LVCTR
?kind:
        .DATA.W     LT_LSRC
?indices:
        .DATA.L     __nj_light_queue_
?control:
        .DATA.L     __nj_light_control_
?pointers:
        .DATA.L     __nj_ptr_chunk_rgb_lt_
?view:
        .DATA.L     __nj_view_matrix_
?work:
        .DATA.L     __nj_tmp_local_mtrx_
?multiply:
        .DATA.L     _njMultiMatrix
?calc_point:
        .DATA.L     _njCalcPoint
?calc_vector:
        .DATA.L     _njCalcVector
?dispatch:
        .DATA.L     __nj_chunk_rgb_lt_func_
?direct:
        .DATA.L     _njChunkDirectLight
?check_point:
        MOV.L       ?point_type,R2
        CMP/EQ      R1,R2
        BF          ?check_spot
        MOV.L       ?point,R3
        BRA         ?advance_light
        MOV.L       R3,@R7
?point_type:
        .DATA.L     LSRC_SPEC_POINT
?point:
        .DATA.L     _njChunkPointLight
?check_spot:
        MOV.L       ?spot_type,R2
        CMP/EQ      R1,R2
        BF          ?skip
        MOV.L       ?spot,R3
        BRA         ?advance_light
        MOV.L       R3,@R7
?spot_type:
        .DATA.L     LSRC_SPOT_LIGHT
?spot:
        .DATA.L     _njChunkSpotLight
?skip:
        MOV.L       ?dummy,R3
        MOV.L       R3,@R7
?advance_light:
        BRA         ?next
        NOP
?dummy:
        .DATA.L     _njChunkDummyLight
?done:
        LDS.L       @R15+,PR
        MOV.L       @R15+,R9
        RTS
        MOV.L       @R15+,R8
}
/* clang-format on */

void njResetChunkLightQueue(void)
{
    _nj_light_queue_.count = 0;
}
