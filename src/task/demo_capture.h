#ifndef JGR_DEMO_CAPTURE_H
#define JGR_DEMO_CAPTURE_H

#include "demos/textures.h"

typedef struct {
    unsigned format[2];
} CaptureFormats;

/* a capture is a list of two textures. prepare_transition loads them from
 * fixed buffers, in a square mode or a rectangular one. capture_formats
 * holds the low bits of a rectangular capture's texture format, indexed by
 * its flag. capture A's flag is texture_flag_a, B's texture_flag_b and C's
 * texture_flag_c */
extern CaptureFormats capture_formats;
/* capture_c, _b and _a point at their capture's list while its textures are
 * loaded. prepare_transition sets each, and release_demo_textures frees the
 * textures and clears it */
extern void *capture_c, *capture_b, *capture_a;
extern TextureName capture_names_c[2], capture_names_b[2], capture_names_a[2];
extern TextureList capture_list_c, capture_list_b, capture_list_a;
extern unsigned char texture_flag_a, texture_flag_b, texture_flag_c;

enum { CAPTURE_SLOT_COUNT = 4 };
/* the handles' addresses, A's twice and then B's and C's. code that reads a
 * handle through its slot sees null once release_demo_textures has run */
extern void **capture_slots[CAPTURE_SLOT_COUNT];

#endif
