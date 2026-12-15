#include "archives/buffers.h"
#include "graffiti/graffiti_overlay.h"
#include "graffiti/graffiti_menu.h"

#pragma aligndata8(graffiti_single_byte)
unsigned char graffiti_single_byte[256] = {
#include "content/graffiti_single_byte.inc"
};

unsigned short graffiti_full_width[256] = {
#include "content/graffiti_full_width.inc"
};

unsigned short graffiti_kana[256] = {
#include "content/graffiti_kana.inc"
};

int graffiti_drop_background = 1;
/* each triple runs small, large, xlarge. the count tables and the load
 * tables are separate copies of the same file types */
GraffitiIds graffiti_custom_count_ids = {
    {GRAFFITI_CUSTOM_SMALL, GRAFFITI_CUSTOM_LARGE, GRAFFITI_CUSTOM_XLARGE}};
GraffitiIds graffiti_save_count_ids = {
    {GRAFFITI_FILE_SMALL, GRAFFITI_FILE_LARGE, GRAFFITI_FILE_XLARGE}};
GraffitiIds graffiti_texture_masks = {{TEXTURE_A, TEXTURE_B, TEXTURE_C}};
GraffitiIds graffiti_texture_groups = {
    {GRF_GRAFFITI_A, GRF_GRAFFITI_B, GRF_GRAFFITI_C}};
GraffitiIds graffiti_custom_load_ids = {
    {GRAFFITI_CUSTOM_SMALL, GRAFFITI_CUSTOM_LARGE, GRAFFITI_CUSTOM_XLARGE}};
GraffitiIds graffiti_save_load_ids = {
    {GRAFFITI_FILE_SMALL, GRAFFITI_FILE_LARGE, GRAFFITI_FILE_XLARGE}};

GraffitiBuffers graffiti_pixel_buffers = {{(unsigned short *)CAPTURE_RECT_A,
                                           (unsigned short *)CAPTURE_RECT_B,
                                           (unsigned short *)CAPTURE_RECT_C}};

/* translucent black over the whole screen, once for each overlay */
#define DIM_COLORS {0x88000000, 0x88000000, 0x88000000, 0x88000000}
#define FULL_SCREEN {{0, 0}, {0, 480}, {640, 480}, {640, 0}}

OverlayColors graffiti_dim_colors = {DIM_COLORS};
OverlayPoints graffiti_dim_points = {FULL_SCREEN};
OverlayColors graffiti_alt_dim_colors = {DIM_COLORS};
OverlayPoints graffiti_alt_dim_points = {FULL_SCREEN};
char graffiti_number_format[] = "%d";
