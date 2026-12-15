/* Ninja's polygon header words, a few of their fields, and its copies of
 * Kamui's list write pointers */
#ifndef NJKAMUI_H
#define NJKAMUI_H

#include <kamui.h>
#include <ninja.h>
#include <sg_xpt.h>

/* PCW_LIST's values for the punch-through and translucent lists */
#define PCW_PUNCHTHROUGH 0x04000000
#define PCW_TRANSLUCENT 0x02000000
/* the control word's low byte: PCW_SHADOW, PCW_VOLUMES, PCW_COLOR,
 * PCW_TEXTURE, PCW_OFFSET, PCW_GOURAUD and PCW_UV16 */
#define PCW_OBJECT_CONTROL 0x000000ff

#define TSP_FACTORS (TSP_SRC | TSP_DST)
/* the TSP word's filter field. TSP_BILINEAR alone filters bilinearly. a
 * trilinear filter takes two passes. TSP_TRILINEAR alone is the pass kamui.h
 * calls KM_TRILINEAR_A, and both bits the pass it calls KM_TRILINEAR_B */
#define TSP_TRILINEAR 0x00004000
#define TSP_BILINEAR 0x00002000
#define TSP_FILTER (TSP_TRILINEAR | TSP_BILINEAR)

/* the address of the current context's color mode */
extern Uint32 *_nj_color_mode_;
/* the descriptor of Kamui's vertex buffer, which holds each list's write
 * pointer */
extern KMVERTEXBUFFDESC _nj_vertex_buffer_;
/* the selected texture's format */
extern Uint32 _nj_texglobal_color_;
/* the chunk header word njSetCnkBlendMode stores */
extern Uint32 _nj_cnk_blend_mode_;

/* Ninja's working copy of a polygon header's four words and of five lists'
 * write pointers. the words are the current vertex context's parameter
 * buffers, and the pointers _nj_vertex_buffer_'s. njGetkmPointer copies them
 * in, and njSetkmPointer copies them back. between the two calls, the setters
 * change the words and the njStart functions send them */
struct nj_parameterkm {
    Uint32 GLOBALPARAMBUFFER;
    Uint32 ISPPARAMBUFFER;
    Uint32 TSPPARAMBUFFER;
    Uint32 TexturePARAMBUFFER;
    Uint32 *opaque_polygon;
    Uint32 *trans_polygon;
    Uint32 *punchthrough_polygon;
    Uint32 *opaque_modifier;
    Uint32 *trans_modifier;
};
extern struct nj_parameterkm _nj_parameterkm_;
/* the top 6 bits of the open list's write pointer, which a store queue
 * address lacks. an njStart function saves them, and njEndVertex puts them
 * back */
extern Uint32 _nj_sq_base_;
/* the address of the open list's write pointer in _nj_parameterkm_.
 * njEndVertex sets the pointer through it */
extern Uint32 **_nj_listtype_;

#endif
