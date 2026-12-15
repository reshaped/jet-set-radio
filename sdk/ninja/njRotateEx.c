#include <ninja.h> /* NOLINT(misc-include-cleaner) */

#ifdef NONMATCHING
#undef njRotateEx
void njRotateEx(Angle *ang, Sint32 lv)
{
    zam_njRotateEx(ang, lv);
}
#else
/* clang-format off */
/* each FTRV pair puts a turn in front of the current matrix, so the axes come
 * in reverse. lv above 0 turns about y, then x, then z. any other lv turns
 * about z, then y, then x */
#pragma inline_asm(njRotateEx)
void njRotateEx(Angle *ang, Sint32 lv)
{
        MOV.L       @R4+,R1
        MOV.L       @R4+,R2
        CMP/PL      R5
        MOV.L       @R4+,R3
        BT          ?about_y
?about_z:
        TST         R3,R3
        BT/S        ?after_z
        LDS         R3,FPUL
        FSCA        FPUL,DR0
        FLDI0       FR3
        FMOV.S      FR0,FR2
        FMOV.S      FR1,FR0
        FMOV.S      FR2,FR1
        FLDI0       FR2
        FMOV.S      FR0,FR5
        FMOV.S      FR1,FR4
        FTRV        XMTRX,FV0
        FNEG        FR4
        FLDI0       FR6
        FLDI0       FR7
        FTRV        XMTRX,FV4
        FSCHG
        FMOV        DR0,XD0
        FMOV        DR2,XD2
        FMOV        DR4,XD4
        FMOV        DR6,XD6
        FSCHG
?after_z:
        CMP/PL      R5
        BT          ?done
?about_y:
        TST         R2,R2
        BT/S        ?about_x
        LDS         R2,FPUL
        FSCA        FPUL,DR0
        FLDI0       FR3
        FMOV.S      FR0,FR2
        FMOV.S      FR1,FR0
        FLDI0       FR1
        FMOV.S      FR0,FR6
        FMOV.S      FR2,FR4
        FNEG        FR2
        FTRV        XMTRX,FV0
        FLDI0       FR5
        FLDI0       FR7
        FTRV        XMTRX,FV4
        FSCHG
        FMOV        DR0,XD0
        FMOV        DR2,XD2
        FMOV        DR4,XD8
        FMOV        DR6,XD10
        FSCHG
?about_x:
        TST         R1,R1
        BT/S        ?after_x
        LDS         R1,FPUL
        FSCA        FPUL,DR0
        FLDI0       FR3
        FMOV.S      FR0,FR2
        FLDI0       FR0
        FMOV.S      FR2,FR5
        FMOV.S      FR1,FR6
        FNEG        FR5
        FTRV        XMTRX,FV0
        FLDI0       FR4
        FLDI0       FR7
        FTRV        XMTRX,FV4
        FSCHG
        FMOV        DR0,XD4
        FMOV        DR2,XD6
        FMOV        DR4,XD8
        FMOV        DR6,XD10
        FSCHG
?after_x:
        CMP/PL      R5
        BT          ?about_z
?done:
        RTS
        NOP
}
/* clang-format on */
#endif
