#ifndef NJCNKSIMPLEENV_H
#define NJCNKSIMPLEENV_H
#include <kamui.h>
#include <machine.h>
#define NJCNK_C_STRIPS
#include "ninja/njcnksimpletex.h"

/* the steps of the environment-mapped simple routines. a C routine draws the
 * strips under NJD_CONTROL_3D_ENV_UV_SCROLL, and an assembly one otherwise.
 * EMIT_ENV sends vertex through the store queue at sq with command. its u and
 * v take nx and ny from -1 to 1 onto the texture's 0 to 1. each is half of nx
 * or ny, plus offset_u or offset_v. the C routine sets each offset to 0.5 plus
 * its scroll. the vertex's diffuse is inten plus ambient, never below ambient
 */
#define EMIT_ENV(vertex, command)                                              \
    pos = &(vertex)->x;                                                        \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos++;                                                              \
    diffuse = *pos++ + ambient;                                                \
    specular = *pos++;                                                         \
    if (diffuse < ambient)                                                     \
        diffuse = ambient;                                                     \
    u = *pos++ * 0.5F + offset_u;                                              \
    v = *pos * 0.5F + offset_v;                                                \
    sq += 8;                                                                   \
    *(Float *)--sq = specular;                                                 \
    *(Float *)--sq = diffuse;                                                  \
    *(Float *)--sq = v;                                                        \
    *(Float *)--sq = u;                                                        \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8

/* a textured strip follows each index with a UV pair, two Sint16s, which an
 * environment-mapped routine skips. R4 walks the strip. SKIP_TEXTURE_UV steps
 * it over a pair. PREFETCH_AHEAD moves it on for PREFETCH_LIST to prefetch the
 * strip there. RESUME_LIST brings it back to just past c's pair. for a
 * strip without UVs the four are empty, and the strip isn't prefetched
 * ahead */
#ifdef NJCNK_ENV_TEXTURE
/* clang-format off */
#pragma asm
        .MACRO      SKIP_TEXTURE_UV
        ADD         #4,R4
        .ENDM
        .MACRO      PREFETCH_AHEAD
        ADD         #20,R4
        .ENDM
        .MACRO      PREFETCH_LIST
        PREF        @R4
        .ENDM
        .MACRO      RESUME_LIST
        ADD         #-16,R4
        .ENDM
#pragma endasm
/* clang-format on */
#else
/* clang-format off */
#pragma asm
        .MACRO      SKIP_TEXTURE_UV
        .ENDM
        .MACRO      PREFETCH_AHEAD
        .ENDM
        .MACRO      PREFETCH_LIST
        .ENDM
        .MACRO      RESUME_LIST
        .ENDM
#pragma endasm
/* clang-format on */
#endif

/* a double-sided routine counts the vertices of its back-facing run in R13. so
 * it can't keep the vertex commands in R13 and R14. it loads a command for each
 * vertex it sends. ENV_BACK_COUNT clears R13. each variant skips a's UV pair in
 * one of ENV_FIRST_INDEX and ENV_BACK_COUNT */
#ifdef NJCNK_ENV_DB
/* clang-format off */
#pragma asm
        .MACRO      ENV_COMMANDS
        .ENDM
        .MACRO      ENV_FIRST_INDEX
        SKIP_TEXTURE_UV
        .ENDM
        .MACRO      ENV_BACK_COUNT
        MOV         #0,R13
        .ENDM
#pragma endasm
/* clang-format on */
#else
/* clang-format off */
#pragma asm
        .MACRO      ENV_COMMANDS
        MOV.L       ?vertex,R13
        MOV.L       ?last_vertex,R14
        .ENDM
        .MACRO      ENV_FIRST_INDEX
        .ENDM
        .MACRO      ENV_BACK_COUNT
        SKIP_TEXTURE_UV
        .ENDM
#pragma endasm
/* clang-format on */
#endif

/* ENV_BEGIN loads the 0.5 at ?half into FR5. it then starts each strip as
 * STRIP_HEAD does, and points R10 at b. ENV_HEAD makes the u and v of a and b
 * in DR10 and DR12. each takes the vertex's nx or ny from -1 to 1 onto 0 to
 * 1. it is half of nx or ny, plus 0.5 */
/* clang-format off */
#pragma asm
        .MACRO      ENV_BEGIN
        ENV_COMMANDS
        MOVA        ?half,R0
        FMOV.S      @R0,FR5
        FSCHG
?strip:
        MOV         #5,R0
        MOV.W       @R4+,R8
        MOV.W       @R4+,R9
        SHLD        R0,R9
        MOV.L       @R15,R0
        SHLL        R0
        FLDI1       FR9
        BF          ?model_winding
        FNEG        FR9
?model_winding:
        ADD         R5,R9
        CMP/PZ      R8
        PREF        @R9
        BT          ?strip_winding
        NEG         R8,R8
        FNEG        FR9
?strip_winding:
        ENV_FIRST_INDEX
        ADD         R8,R3
        ADD         #-2,R8
        MOV         #0,R12
        ENV_BACK_COUNT
        MOV         #5,R0
        MOV.W       @R4+,R10
        SHLD        R0,R10
        ADD         R5,R10
        PREF        @R10
        .ENDM

        .MACRO      ENV_HEAD
        ENV_BEGIN
        MOV         #24,R0
        FMOV        @(R0,R9),DR10
        FMUL        FR5,FR10
        FMUL        FR5,FR11
        SKIP_TEXTURE_UV
        FADD        FR5,FR10
        FADD        FR5,FR11
        FMOV        @(R0,R10),DR12
        FMUL        FR5,FR12
        FMUL        FR5,FR13
        FADD        FR5,FR12
        FADD        FR5,FR13
        .ENDM

; ENV_AREA tests the facing of a, b, c as CULL_BACK does. meanwhile it loads
; c's nx and ny into DR14, which ADVANCE_ENV makes c's u and v as the
; triangle moves on
        .MACRO      ENV_TRIANGLE
?triangle:
        MOV.W       @R4+,R11
        ADD         #4,R9
        FSCHG
        MOV         #5,R0
        FMOV.S      @R9+,FR0
        ADD         #4,R10
        FMOV.S      @R9+,FR6
        SHLD        R0,R11
        FMOV.S      @R10+,FR1
        ADD         R5,R11
        FMOV.S      @R10+,FR7
        PREF        @R11
        FSUB        FR1,FR0
        ADD         #4,R11
        FSUB        FR7,FR6
        ADD         #-12,R10
        PREFETCH_AHEAD
        FMOV.S      @R11+,FR2
        ADD         #-12,R9
        FSUB        FR1,FR2
        FMOV.S      @R11+,FR8
        FMUL        FR2,FR6
        ADD         #12,R11
        FSUB        FR7,FR8
        FSCHG
        .ENDM

        .MACRO      ENV_TEST
        FMUL        FR0,FR8
        PREFETCH_LIST
        FLDI0       FR7
        FSUB        FR8,FR6
        ADD         #-24,R11
        FMUL        FR9,FR6
        RESUME_LIST
        FCMP/GT     FR6,FR7
        FNEG        FR9
        BF/S        ?close_front
        TST         R12,R12
        .ENDM

        .MACRO      ENV_AREA
        ENV_TRIANGLE
        FMOV        @R11,DR14
        ENV_TEST
        .ENDM

        .MACRO      ADVANCE_ENV
        FMUL        FR5,FR14
        MOV         R10,R9
        FMUL        FR5,FR15
        ADD         R6,R4
        FADD        FR5,FR14
        MOV         R11,R10
        FADD        FR5,FR15
        DT          R8
        FMOV        DR12,DR10
        BF/S        ?triangle
        FMOV        DR14,DR12
        .ENDM
#pragma endasm
/* clang-format on */
#endif
