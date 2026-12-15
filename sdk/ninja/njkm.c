/* Ninja's polygon headers. the setters here change the header words. the
 * njStart functions send a header to a list through the SH-4's store queues */
#include <kamui.h>
#include <machine.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "ninja/njkamui.h"

/* the SH-4's queue address control registers, one for each store queue */
#define QACR0 (*(Uint32 *)0xff000038)
#define QACR1 (*(Uint32 *)0xff00003c)

/* a list's address, split for the store queues. SQ_AREA moves its bits 26 to
 * 28 into a QACR's area field. SQ_OFFSET keeps its low 26 bits, which place
 * it in the store queue area at SQ_BASE. LIST_TOP keeps its top 6 bits, which
 * njEndVertex puts back. SQ_WORDS counts the words of one store queue, the 32
 * bytes a prefetch sends */
#define SQ_AREA(ptr) (((ptr) >> 24) & 0x1c)
#define SQ_OFFSET 0x03ffffff
#define SQ_BASE 0xe0000000
#define LIST_TOP 0xfc000000
#define SQ_WORDS 8
/* the words of a long header, whose 64 bytes fill two store queues */
#define LONG_HEADER_WORDS (2 * SQ_WORDS)

/* blend factor codes. SRC shifts one into TSP_SRC, and DST into TSP_DST */
#define BLEND_ZERO 0
#define BLEND_ONE 1
#define BLEND_SRC_ALPHA 4
#define BLEND_INV_SRC_ALPHA 5
#define SRC(factor) ((Uint32)(factor) << 29)
#define DST(factor) ((Uint32)(factor) << 26)

/* an opaque or punch-through header's TSP word takes TSP_OPAQUE or
 * TSP_PUNCHTHROUGH in place of its TSP_BLEND bits. TSP_OPAQUE sets
 * TSP_IGNORE_ALPHA too. a punch-through header keeps that bit as the TSP word
 * has it */
#define TSP_BLEND (TSP_FACTORS | TSP_ALPHA)
#define TSP_OPAQUE (SRC(BLEND_ONE) | DST(BLEND_ZERO) | TSP_IGNORE_ALPHA)
#define TSP_PUNCHTHROUGH (SRC(BLEND_SRC_ALPHA) | DST(BLEND_INV_SRC_ALPHA))

/* the control word of a modifier volume's header. the header adds the current
 * control word's PCW_CLIP bits to it. MODIFIER_LAST_PCW is the word for the
 * header of the volume's last triangle. in both, the PCW_LIST field is 1,
 * kamui.h's KM_OPAQUE_MODIFIER. njStartTransModifier sends that field
 * unchanged */
#define MODIFIER_PCW 0x81000000
#define MODIFIER_LAST_PCW (MODIFIER_PCW | PCW_VOLUMES)
/* the control word of an opaque sprite's header, without a texture and with
 * one */
#define SPRITE_PCW 0xa0800000
#define SPRITE_TEXTURE_PCW (SPRITE_PCW | PCW_TEXTURE | PCW_UV16)

/* a sprite header's control word: pcw, or pcw with PCW_SHADOW. the bit is
 * added under NJD_CONTROL_3D_SHADOW. it is added too when the current control
 * word has a PCW_CLIP bit. that bit is tested and not copied */
#define WITH_SPRITE_SHADOW(pcw)                                                \
    (((_nj_parameterkm_.GLOBALPARAMBUFFER & PCW_CLIP) |                        \
      (_nj_control_3d_flag_ & NJD_CONTROL_3D_SHADOW))                          \
         ? ((pcw) | PCW_SHADOW)                                                \
         : (pcw))

/* a color mode's bits in the control word, and in the TSP word */
#define MODE_PCW (PCW_TRANSLUCENT | PCW_OBJECT_CONTROL)
#define MODE_TSP (TSP_ALPHA | TSP_IGNORE_ALPHA)
/* a color mode with either of these bits is translucent */
#define MODE_TRANS (PCW_TRANSLUCENT | TSP_ALPHA)

/* _nj_control_3d_flag_'s bit under which the translucent and punch-through
 * lists trade places. njGetkmPointer takes each list's write pointer as the
 * other's. njSetkmPointer gives each pointer back to the list it came from. a
 * bit that changes between the two calls leaves each list with the other's
 * pointer */
#define CONTROL_3D_USE_PUNCHTHROUGH 0x4000

struct nj_parameterkm _nj_parameterkm_;
Uint32 _nj_sq_base_;
Uint32 **_nj_listtype_;

/* the second TSP and texture word of a two-volume polygon's header, which
 * only the Tex 2p functions send */
Uint32 _nj_TSPPARAMBUFFER_2_;
Uint32 _nj_TexturePARAMBUFFER_2_;

void njGetkmPointer(void)
{
    _nj_parameterkm_.GLOBALPARAMBUFFER = _nj_current_ctx_->GLOBALPARAMBUFFER;
    _nj_parameterkm_.ISPPARAMBUFFER = _nj_current_ctx_->ISPPARAMBUFFER;
    _nj_parameterkm_.TSPPARAMBUFFER = _nj_current_ctx_->TSPPARAMBUFFER;
    _nj_parameterkm_.TexturePARAMBUFFER = _nj_current_ctx_->TexturePARAMBUFFER;
    _nj_parameterkm_.opaque_polygon =
        _nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_POLYGON];
    _nj_parameterkm_.opaque_modifier =
        _nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_MODIFIER];
    _nj_parameterkm_.trans_modifier =
        _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_MODIFIER];
    if (_nj_control_3d_flag_ & CONTROL_3D_USE_PUNCHTHROUGH) {
        _nj_parameterkm_.trans_polygon =
            _nj_vertex_buffer_.pCurrentPtr[KM_PUNCHTHROUGH_POLYGON];
        _nj_parameterkm_.punchthrough_polygon =
            _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON];
    } else {
        _nj_parameterkm_.trans_polygon =
            _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON];
        _nj_parameterkm_.punchthrough_polygon =
            _nj_vertex_buffer_.pCurrentPtr[KM_PUNCHTHROUGH_POLYGON];
    }
}

void njSetkmPointer(void)
{
    _nj_current_ctx_->GLOBALPARAMBUFFER = _nj_parameterkm_.GLOBALPARAMBUFFER;
    _nj_current_ctx_->ISPPARAMBUFFER = _nj_parameterkm_.ISPPARAMBUFFER;
    _nj_current_ctx_->TSPPARAMBUFFER = _nj_parameterkm_.TSPPARAMBUFFER;
    _nj_current_ctx_->TexturePARAMBUFFER = _nj_parameterkm_.TexturePARAMBUFFER;
    _nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_POLYGON] =
        _nj_parameterkm_.opaque_polygon;
    _nj_vertex_buffer_.pCurrentPtr[KM_OPAQUE_MODIFIER] =
        _nj_parameterkm_.opaque_modifier;
    _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_MODIFIER] =
        _nj_parameterkm_.trans_modifier;
    if (_nj_control_3d_flag_ & CONTROL_3D_USE_PUNCHTHROUGH) {
        _nj_vertex_buffer_.pCurrentPtr[KM_PUNCHTHROUGH_POLYGON] =
            _nj_parameterkm_.trans_polygon;
        _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON] =
            _nj_parameterkm_.punchthrough_polygon;
    } else {
        _nj_vertex_buffer_.pCurrentPtr[KM_TRANS_POLYGON] =
            _nj_parameterkm_.trans_polygon;
        _nj_vertex_buffer_.pCurrentPtr[KM_PUNCHTHROUGH_POLYGON] =
            _nj_parameterkm_.punchthrough_polygon;
    }
}

/* each njStart function below keeps the contract ninja.h states for the ones
 * it declares. it maps its list's write pointer into the store queue area. it
 * writes the header's words there from the last down, and prefetch sends the
 * store queue's 32 bytes. a long header fills and sends a second store queue
 * the same way. the write pointer itself moves only at njEndVertex.
 *
 * each part of a function's name says what its header holds:
 *
 *   NonTex    no texture word: word 3 stays as the store queue held it
 *   Opaque    TSP_OPAQUE in place of each TSP word's TSP_BLEND bits
 *   Trans     each TSP word as it stands
 *   Punch     TSP_PUNCHTHROUGH in that place, and PCW_PUNCHTHROUGH as the
 *             control word's PCW_LIST
 *   2p        a two-volume polygon's second TSP word in word 4, and its
 *             second texture word in word 5. a NonTex 2p header repeats its
 *             first TSP word in word 4, and writes no word 5
 *   Sprite    a control word from WITH_SPRITE_SHADOW, and color in word 4.
 *             SpriteTrans sets TSP_ALPHA and clears TSP_IGNORE_ALPHA
 *   Intens    color's four words in words 4 to 7
 *   IntensH   a long header: the same color in words 8 to 11, and offset in
 *             words 12 to 15. words 4 to 7 stay as the store queue held them
 *   Intens2p  a long header: color in words 8 to 11, and color2 in words 12
 *             to 15 */

void *njStartVertexNonTexOpaque(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 3;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexNonTexOpaque2p(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;
    register Uint32 tsp;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 5;
    tsp = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = tsp;
    --sq;
    *--sq = tsp;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexNonTexTrans(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 3;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexNonTexTrans2p(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 5;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    --sq;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexOpaque(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexOpaque2p(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 6;
    *--sq = _nj_TexturePARAMBUFFER_2_;
    *--sq = (_nj_TSPPARAMBUFFER_2_ & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexTrans(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexTrans2p(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 6;
    *--sq = _nj_TexturePARAMBUFFER_2_;
    *--sq = _nj_TSPPARAMBUFFER_2_;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexPunch(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.punchthrough_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_PUNCHTHROUGH;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & ~PCW_LIST) | PCW_PUNCHTHROUGH;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.punchthrough_polygon;
    return sq;
}

void *njStartVertexTexPunchIntens(Uint32 *color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.punchthrough_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 4;
    sq += SQ_WORDS;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_PUNCHTHROUGH;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & ~PCW_LIST) | PCW_PUNCHTHROUGH;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.punchthrough_polygon;
    return sq;
}

void *njStartVertexTexPunchIntensH(Uint32 *color, Uint32 *offset)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.punchthrough_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    offset += 3;
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_PUNCHTHROUGH;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & ~PCW_LIST) | PCW_PUNCHTHROUGH;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *offset;
    *--sq = *--offset;
    *--sq = *--offset;
    *--sq = *--offset;
    *--sq = *color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.punchthrough_polygon;
    return sq;
}

void *njStartVertexNonTexOpaqueIntens(Float *color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 4;
    sq += SQ_WORDS;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    --sq;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexNonTexOpaqueIntens2p(Uint32 *color, Uint32 *color2)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;
    register Uint32 tsp;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    color2 += 3;
    sq += 5;
    tsp = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = tsp;
    --sq;
    *--sq = tsp;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexNonTexTransIntens(Float *color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 4;
    sq += SQ_WORDS;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    --sq;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexNonTexTransIntens2p(Uint32 *color, Uint32 *color2)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    color2 += 3;
    sq += 5;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    --sq;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexOpaqueIntens(Float *color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 4;
    sq += SQ_WORDS;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexOpaqueIntens2p(Uint32 *color, Uint32 *color2)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    color2 += 3;
    sq += 6;
    *--sq = _nj_TexturePARAMBUFFER_2_;
    *--sq = (_nj_TSPPARAMBUFFER_2_ & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexTransIntens(Float *color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 4;
    sq += SQ_WORDS;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexTransIntens2p(Uint32 *color, Uint32 *color2)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    color2 += 3;
    sq += 6;
    *--sq = _nj_TexturePARAMBUFFER_2_;
    *--sq = _nj_TSPPARAMBUFFER_2_;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *--color2;
    *--sq = *color;
    *--sq = *--color;
    *--sq = *--color;
    *--sq = *--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexTexOpaqueIntensH(Float *color, Float *offset)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    offset += 3;
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *(Uint32 *)offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexTransIntensH(Float *color, Float *offset)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    color += 3;
    offset += 3;
    sq += 4;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = _nj_parameterkm_.TSPPARAMBUFFER;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = _nj_parameterkm_.GLOBALPARAMBUFFER;
    prefetch(sq);
    sq += LONG_HEADER_WORDS;
    *--sq = *(Uint32 *)offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)--offset;
    *--sq = *(Uint32 *)color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    *--sq = *(Uint32 *)--color;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartVertexNonTexSpriteOpaque(Uint32 color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 5;
    *--sq = color;
    --sq;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = WITH_SPRITE_SHADOW(SPRITE_PCW);
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexSpriteOpaque(Uint32 color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 5;
    *--sq = color;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_BLEND) | TSP_OPAQUE;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = WITH_SPRITE_SHADOW(SPRITE_TEXTURE_PCW);
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_polygon;
    return sq;
}

void *njStartVertexTexSpriteTrans(Uint32 color)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_polygon;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 5;
    *--sq = color;
    *--sq = _nj_parameterkm_.TexturePARAMBUFFER;
    *--sq = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_IGNORE_ALPHA) | TSP_ALPHA;
    *--sq = _nj_parameterkm_.ISPPARAMBUFFER;
    *--sq = WITH_SPRITE_SHADOW(SPRITE_TEXTURE_PCW | PCW_TRANSLUCENT);
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_polygon;
    return sq;
}

void *njStartModifier(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.opaque_modifier;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 2;
    *--sq = KM_MODIFIER_NORMAL_POLY;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & PCW_CLIP) | MODIFIER_PCW;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.opaque_modifier;
    return sq;
}

void *njStartTransModifier(void)
{
    register Uint32 list = (Uint32)_nj_parameterkm_.trans_modifier;
    register Uint32 *sq;

    sq = (Uint32 *)((list & SQ_OFFSET) | SQ_BASE);
    _nj_sq_base_ = list & LIST_TOP;
    QACR0 = QACR1 = SQ_AREA(list);
    sq += 2;
    *--sq = KM_MODIFIER_NORMAL_POLY;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & PCW_CLIP) | MODIFIER_PCW;
    prefetch(sq);
    sq += SQ_WORDS;
    _nj_listtype_ = &_nj_parameterkm_.trans_modifier;
    return sq;
}

void *njEndModifier(Uint32 *sq)
{
    sq += 2;
    *--sq = KM_MODIFIER_INCLUDE_LAST_POLY;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & PCW_CLIP) | MODIFIER_LAST_PCW;
    prefetch(sq);
    sq += SQ_WORDS;
    return sq;
}

/* njEndModifier, with KM_MODIFIER_EXCLUDE_LAST_POLY as the ISP word */
void *njEndModifierClip(Uint32 *sq)
{
    sq += 2;
    *--sq = KM_MODIFIER_EXCLUDE_LAST_POLY;
    *--sq = (_nj_parameterkm_.GLOBALPARAMBUFFER & PCW_CLIP) | MODIFIER_LAST_PCW;
    prefetch(sq);
    sq += SQ_WORDS;
    return sq;
}

/* NOLINTNEXTLINE(readability-non-const-parameter) */
void njEndVertex(Uint32 *vertex)
{
    *_nj_listtype_ = (Uint32 *)(((Uint32)vertex & SQ_OFFSET) | _nj_sq_base_);
}

void njSetkmColorMode(Uint32 mode)
{
    register Uint32 pcw = _nj_parameterkm_.GLOBALPARAMBUFFER & ~MODE_PCW;
    register Uint32 tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~MODE_TSP;
    register Uint32 isp;
    Uint32 flags;

    pcw |= mode & MODE_PCW;
    tsp |= mode & MODE_TSP;
    /* the ISP word is stored back below as it is read here */
    isp = _nj_parameterkm_.ISPPARAMBUFFER;
    flags = _nj_control_3d_flag_;
    if (flags & NJD_CONTROL_3D_SHADOW) {
        /* into the next test's body, which sets the bit */
        goto shadow;
    } else if ((flags & NJD_CONTROL_3D_SHADOW_OPAQUE) && !(mode & MODE_TRANS)) {
    shadow:
        pcw |= PCW_SHADOW;
    } else {
        pcw &= ~PCW_SHADOW;
    }
    _nj_parameterkm_.GLOBALPARAMBUFFER = pcw;
    _nj_parameterkm_.ISPPARAMBUFFER = isp;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
    *_nj_color_mode_ = mode;
}

/* njSetkmColorMode for a two-volume polygon. the second TSP word takes
 * mode's MODE_TSP bits too. PCW_SHADOW and PCW_VOLUMES are set, whatever
 * _nj_control_3d_flag_ holds. the ISP word is read and stored back unchanged
 * here too */
void njSetkmColorMode2p(Uint32 mode)
{
    register Uint32 pcw = _nj_parameterkm_.GLOBALPARAMBUFFER & ~MODE_PCW;
    register Uint32 isp = _nj_parameterkm_.ISPPARAMBUFFER;
    register Uint32 tsp = _nj_parameterkm_.TSPPARAMBUFFER & ~MODE_TSP;
    register Uint32 tsp2 = _nj_TSPPARAMBUFFER_2_ & ~MODE_TSP;

    pcw |= mode & MODE_PCW;
    tsp |= mode & MODE_TSP;
    tsp2 |= mode & MODE_TSP;
    pcw |= PCW_SHADOW | PCW_VOLUMES;
    _nj_parameterkm_.GLOBALPARAMBUFFER = pcw;
    _nj_parameterkm_.ISPPARAMBUFFER = isp;
    _nj_parameterkm_.TSPPARAMBUFFER = tsp;
    _nj_TSPPARAMBUFFER_2_ = tsp2;
    *_nj_color_mode_ = mode;
}

Sint32 njSetkmTextureNum(Uint32 n)
{
    NJS_TEXMEMLIST *tex =
        (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    register Uint32 word;

    if (tex->globalIndex != _nj_current_texture ||
        _nj_current_texture_bank != tex->bank) {
        _nj_current_texture = tex->globalIndex;
        _nj_current_texture_bank = tex->bank;
        word = _nj_parameterkm_.TSPPARAMBUFFER;
        word &= ~TSP_UV_SIZE;
        word |= tex->tspparambuffer & TSP_UV_SIZE;
        _nj_parameterkm_.TSPPARAMBUFFER = word;
        word = tex->texparambuffer;
        _nj_parameterkm_.TexturePARAMBUFFER = word;
        _nj_texglobal_color_ =
            tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    }
    return _nj_texglobal_color_;
}

/* select entry n of the current texture list for a two-volume polygon's
 * second volume, on every call. the second TSP word becomes the first with
 * the texture's TSP_UV_SIZE bits. the second texture word becomes the
 * texture's. it returns the texture's format, which _nj_texglobal_color_ takes.
 * the current texture stays as it was. so njSetkmTextureNum, called next for
 * that texture, returns this one's format */
Sint32 njSetkmTextureNum2p(Uint32 n)
{
    NJS_TEXMEMLIST *tex =
        (NJS_TEXMEMLIST *)_nj_current_texlist->textures[n].texaddr;
    Uint32 tsp;
    Uint32 texture;

    tsp = (_nj_parameterkm_.TSPPARAMBUFFER & ~TSP_UV_SIZE) |
          (tex->tspparambuffer & TSP_UV_SIZE);
    _nj_TSPPARAMBUFFER_2_ = tsp;
    texture = tex->texparambuffer;
    _nj_TexturePARAMBUFFER_2_ = texture;
    _nj_texglobal_color_ =
        tex->texinfo.texsurface.Type >> TEXSURFACE_FORMAT_SHIFT;
    return _nj_texglobal_color_;
}
