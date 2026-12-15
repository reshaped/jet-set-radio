#include <ninja.h> /* NOLINT(misc-include-cleaner) */

/* clang-format off */
#pragma inline_asm(njSetCameraAngle)
void njSetCameraAngle(NJS_CAMERA *c, Angle ang)
{
; the byte offset of ang in NJS_CAMERA
CAM_ANG:        .EQU    28
        RTS
        MOV.L       R5,@(CAM_ANG,R4)
}
/* clang-format on */
