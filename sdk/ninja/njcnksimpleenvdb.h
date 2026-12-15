#ifndef NJCNKSIMPLEENVDB_H
#define NJCNKSIMPLEENVDB_H
#define NJCNK_ENV_DB
#include "ninja/njcnksimpleenv.h"
#include "ninja/njcnksimpletexdb.h"

/* the double-sided environment-mapped steps. EMIT_FRONT and EMIT_BACK send
 * vertex through the store queue at sq with command, u and v. a front face's
 * diffuse is inten plus ambient, and a back face's ambient minus inten. neither
 * goes below ambient. a back face also negates spec. the C routines make each
 * vertex's u and v once. a change of facing sends b twice, to end one run and
 * to start the next */
#define ENV_POSITION(vertex)                                                   \
    pos = &(vertex)->x;                                                        \
    x = *pos++;                                                                \
    y = *pos++;                                                                \
    ooz = *pos++

#define ENV_OUTPUT(u, v, command)                                              \
    if (diffuse < ambient)                                                     \
        diffuse = ambient;                                                     \
    sq += 8;                                                                   \
    *(Float *)--sq = specular;                                                 \
    *(Float *)--sq = diffuse;                                                  \
    *(Float *)--sq = (v);                                                      \
    *(Float *)--sq = (u);                                                      \
    *(Float *)--sq = ooz;                                                      \
    *(Float *)--sq = y;                                                        \
    *(Float *)--sq = x;                                                        \
    *--sq = (command);                                                         \
    prefetch(sq);                                                              \
    sq += 8

#define EMIT_FRONT(vertex, u, v, command)                                      \
    ENV_POSITION(vertex);                                                      \
    diffuse = *pos++ + ambient;                                                \
    specular = *pos;                                                           \
    ENV_OUTPUT(u, v, command)

#define EMIT_BACK(vertex, u, v, command)                                       \
    ENV_POSITION(vertex);                                                      \
    diffuse = ambient - *pos++;                                                \
    specular = -*pos;                                                          \
    ENV_OUTPUT(u, v, command)

/* clang-format off */
#pragma asm
        .MACRO      ENV_DB_TRIANGLE
?triangle:
        MOV.W       @R4+,R11
        FSCHG
        ADD         #4,R9
        ADD         #4,R10
        FMOV.S      @R9+,FR0
        MOV         #5,R0
        FMOV.S      @R9+,FR6
        SHLD        R0,R11
        FMOV.S      @R10+,FR1
        ADD         R5,R11
        FMOV.S      @R10+,FR7
        PREF        @R11
        ADD         #-12,R9
        FSUB        FR1,FR0
        ADD         #-12,R10
        FSUB        FR7,FR6
        ADD         #4,R11
        FMOV.S      @R11+,FR2
        .ENDM

        .MACRO      ENV_DB_AREA
        ENV_DB_TRIANGLE
        PREFETCH_AHEAD
        FMOV.S      @R11+,FR8
        FSUB        FR1,FR2
        ADD         #12,R11
        FSCHG
        FSUB        FR7,FR8
        PREFETCH_LIST
        FMUL        FR0,FR8
        FMOV        @R11,DR14
        FMUL        FR2,FR6
        FLDI0       FR7
        FSUB        FR8,FR6
        RESUME_LIST
        FMUL        FR9,FR6
        FCMP/GT     FR6,FR7
        FNEG        FR9
        BF/S        ?back_face
        ADD         #-24,R11
        .ENDM
#pragma endasm
/* clang-format on */
#endif
