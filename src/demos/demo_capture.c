/* captures A, B and C hold the small, large and extra-large graffiti as
 * rectangular textures. for the credits' replay, each holds a square panel
 * instead. capture_a, _b and _c point at each capture's list while it is
 * loaded, and are null otherwise. capture_slots indexes them by a target's
 * group, 1 to 3 for the three sizes. slot 0 repeats A */
#include "task/demo_capture.h"

/* a capture's list names its image first. a rectangular capture's list
 * then names the tile all three share. a square capture's names its image
 * again */
#define CAPTURE_TEXTURES 2

void *capture_c, *capture_b, *capture_a;
TextureName capture_names_c[CAPTURE_TEXTURES],
    capture_names_b[CAPTURE_TEXTURES], capture_names_a[CAPTURE_TEXTURES];

void **capture_slots[] = {&capture_a, &capture_a, &capture_b, &capture_c};

TextureList capture_list_c = {capture_names_c, CAPTURE_TEXTURES};
TextureList capture_list_b = {capture_names_b, CAPTURE_TEXTURES};
TextureList capture_list_a = {capture_names_a, CAPTURE_TEXTURES};

/* Ninja's NJD_TEXFMT_ARGB_1555 and NJD_TEXFMT_ARGB_4444 have these values.
 * ninja.h can't be included here: its njSetTexture takes an NJS_TEXLIST,
 * and textures/texture.h's takes a TextureList */
#define ARGB1555 0
#define ARGB4444 2

/* a rectangular capture's color format, indexed by its flag:
 * texture_flag_a, _b or _c. set_texture_flags sets the flag for graffiti
 * the graffiti reader loaded, selecting ARGB1555. a clear flag selects
 * ARGB4444 */
CaptureFormats capture_formats = {{ARGB4444, ARGB1555}};
