#include "ninja/njcnkeasy.h"

/* send the strips of list as untextured vertices at sq, and return the
 * address after the last. a vertex is the EasyVertex its index names, with
 * intensity as its color word. no triangle is culled. every strip's length is
 * added to _nj_draw_polygon_ and _nj_calc_polygon_.
 *
 * count's low 14 bits are the strip count. its bits 14 and 15 count the Sint16s
 * to skip after each index from a strip's third. there must be at least one
 * strip, and three vertices in each.
 *
 * a vertex goes out as eight words. they are the command, the record's first
 * three Floats and two words left unwritten. then come the intensity, and an
 * unused last word that holds KM_VERTEXPARAM_ENDOFSTRIP */
/* clang-format off */
#pragma inline_asm(njCnkEasyPolygon)
Uint32 *njCnkEasyPolygon(Sint16 *list, EasyVertex *vertices, Uint32 count,
                         Uint32 *sq)
{
        MOV.L       R9,@-R15
        MOV.L       R8,@-R15
        BEGIN_STRIPS FR9
        MOV         #4,R9
?strip:
        MOV.W       @R4+,R2
        MOV.W       @R4+,R8
        SHLD        R9,R8
        CMP/PZ      R2
        ADD         R5,R8
        PREF        @R8
        BT          ?first
        NEG         R2,R2
?first:
        ADD         R2,R0
        FMOV.S      @R8+,FR1
        FMOV.S      @R8+,FR2
        ADD         R2,R1
        FMOV.S      @R8+,FR3
        ADD         #-2,R2
        FMOV.S      @R8+,FR8
        MOV.W       @R4+,R8
        FMOV        FR5,FR0
        SHLD        R9,R8
        FSCHG
        ADD         R5,R8
        PREF        @R8
        ADD         #32,R7
        FMOV        DR8,@-R7
        ADD         #-8,R7
        FMOV        DR2,@-R7
        FMOV        DR0,@-R7
        PREF        @R7
        ADD         #32,R7
        FSCHG
        FMOV.S      @R8+,FR1
        FMOV.S      @R8+,FR2
        FMOV.S      @R8+,FR3
        FMOV.S      @R8+,FR8
?triangle:
        MOV.W       @R4+,R8
        FSCHG
        SHLD        R9,R8
        ADD         R5,R8
        PREF        @R8
        ADD         #32,R7
        FMOV        DR8,@-R7
        ADD         #-8,R7
        FMOV        DR2,@-R7
        ADD         R6,R4
        FMOV        DR0,@-R7
        PREF        @R7
        FSCHG
        FMOV.S      @R8+,FR1
        ADD         #32,R7
        FMOV.S      @R8+,FR2
        DT          R2
        FMOV.S      @R8+,FR3
        BF/S        ?triangle
        FMOV.S      @R8+,FR8
        FMOV        FR9,FR0
        ADD         #32,R7
        FSCHG
        FMOV        DR8,@-R7
        ADD         #-8,R7
        FMOV        DR2,@-R7
        DT          R3
        FMOV        DR0,@-R7
        PREF        @R7
        FSCHG
        BF/S        ?strip
        ADD         #32,R7
        COUNT_STRIPS
        RTS
        MOV.L       @R15+,R9
        STRIP_CONSTANTS
}
/* clang-format on */
