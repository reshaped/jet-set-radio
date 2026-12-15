#include <ninja.h>

/* set c's n_clip to n and its f_clip to f, each clamped to -65535 to -1.
 * njSetCamera(c) negates them into _nj_near_clip_ and _nj_far_clip_ */
/* clang-format off */
#pragma inline_asm(njSetCameraDepth)
void njSetCameraDepth(NJS_CAMERA *c, Float n, Float f)
{
; byte offsets of n_clip and f_clip in NJS_CAMERA
CAM_N_CLIP:     .EQU    32
CAM_F_CLIP:     .EQU    36
        MOVA        ?near_limit,R0
        FMOV.S      @R0,FR7
        FCMP/GT     FR7,FR4
        BF          ?n_not_nearer
        FMOV        FR7,FR4
?n_not_nearer:
        MOVA        ?far_limit,R0
        FMOV.S      @R0,FR6
        FCMP/GT     FR4,FR6
        BF          ?n_not_farther
        FMOV        FR6,FR4
?n_not_farther:
        FCMP/GT     FR7,FR5
        BF          ?f_not_nearer
        FMOV        FR7,FR5
?f_not_nearer:
        FCMP/GT     FR5,FR6
        BF/S        ?store
        MOV         #CAM_N_CLIP,R0
        FMOV        FR6,FR5
?store:
        FMOV.S      FR4,@(R0,R4)
        MOV         #CAM_F_CLIP,R0
        RTS
        FMOV.S      FR5,@(R0,R4)
        .RES.W      1
?near_limit:
        .FDATA.S    F'-1.0
?far_limit:
        .FDATA.S    F'-65535.0
}
/* clang-format on */
