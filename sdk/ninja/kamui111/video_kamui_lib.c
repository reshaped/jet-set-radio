/* Kamui's frame buffer and video signal setup for a display mode. kmiFBControl
 * records the frame buffer's register values without writing them. kmiInitPAL,
 * kmiInitNTSC and kmiInitVGA record a signal's register values and write
 * them */
#define KAMUI_111
#include <kamui.h>
#include <sg_xpt.h>

/* the video chip's registers, as the offsets kmiReadRegister and
 * kmiVerifyWriteRegister take */
#define FB_READ_CONTROL 0x044
#define FB_READ_SIZE 0x05c
#define HBLANK_INTERRUPT 0x0c8
#define VBLANK_INTERRUPT 0x0cc
#define SYNC_CONTROL 0x0d0
#define HBLANK 0x0d4
#define SYNC_LOAD 0x0d8
#define VBLANK 0x0dc
#define SYNC_WIDTH 0x0e0
#define VIDEO_CONTROL 0x0e8
#define VIDEO_START_X 0x0ec
#define VIDEO_START_Y 0x0f0
#define SYNC_STATUS 0x10c

/* VIDEO_CONTROL's bit that blanks the picture, and its position */
#define VIDEO_BLANK 8
#define VIDEO_BLANK_SHIFT 3
/* SYNC_STATUS's bits for the scan line the signal is on */
#define SCAN_LINE 0x3ff

/* the frame buffer's pixel formats. the renderer writes pixels in a WRITE_
 * format, and the display reads them in a READ_ one */
#define WRITE_RGB555 0
#define WRITE_RGB565 1
#define WRITE_ARGB1555 3
#define WRITE_RGB888 4
#define WRITE_ARGB8888 6
#define READ_RGB555 0
#define READ_RGB565 1
#define READ_RGB888 2
#define READ_RGB0888 3

/* 1 for PAL output with KM_DSPMODE_HEIGHT_EXT set, else 0 */
#define EXTENDED_PAL                                                           \
    ((kmiDeviceExtension.display_mode & (KM_PAL | KM_DSPMODE_HEIGHT_EXT)) ==   \
     (KM_PAL | KM_DSPMODE_HEIGHT_EXT))

/* vscale's factor of 1, which keeps the lines one to one */
#define VSCALE_ONE 0x400

/* a tile's side, in pixels */
#define TILE_SIZE 32
/* the most rows of tiles kmiFBControl gives a frame, 480 lines */
#define MOST_TILES_Y 15

/* the frame buffer's settings, which store_frame packs into
 * kmiDeviceExtension's register values */
struct frame_setup {
    /* the length of a line the display reads, in longs, less one */
    KMINT32 width;
    /* the lines the display reads for each field, less one. kmiFBControl takes
     * one more off wherever it sets vscale other than VSCALE_ONE */
    KMINT32 lines;
    /* the longs the display skips between two lines it reads, plus one */
    KMINT32 modulus;
    KMINT32 hscale; /* 1 has the scaler halve the picture's width */
    /* the scaler's vertical factor, in units of VSCALE_ONE */
    KMINT32 vscale;
    /* filter0 and filter1, the flicker filter's two weights */
    KMINT32 filter0;
    KMINT32 filter1;
    KMINT32 scaler_field;
    KMINT32 enable;
    KMINT32 interlace; /* store_frame doesn't read it */
    KMINT32 repeat_lines;
    KMINT32 dither;
    KMINT32 write_format;
    KMINT32 pad_value;
    KMINT32 alpha_cutoff;
    KMINT32 depth;
    KMINT32 concat;
    KMINT32 stride; /* a written line's length, in 8-byte units */
    KMINT32 unk_48;
    KMINT32 unk_4c;
    KMINT32 unk_50;
    KMINT32 clip_x_max;
    KMINT32 clip_x_min;
    KMINT32 clip_y_max;
    KMINT32 clip_y_min;
    KMINT32 strip_buffer;
    KMINT32 strip_lines;
    KMINT32 full_clock;
    KMINT32 key_threshold;
};

/* the video signal's settings, which write_signal packs into
 * kmiDeviceExtension's register values. its horizontal timing counts pixel
 * clocks, and its vertical timing counts lines */
struct signal_setup {
    KMINT32 hblank_end;
    KMINT32 hblank_start;
    KMINT32 line_clocks; /* a line's pixel clocks, less one */
    KMINT32 vblank_end;
    KMINT32 vblank_start;
    /* the lines of a frame sent as two fields, or else of one field, less
     * one */
    KMINT32 lines;
    KMINT32 hsync_width;
    KMINT32 vsync_width;
    KMINT32 broad_width;
    KMINT32 equalize_width;
    KMINT32 ntsc;
    KMINT32 pal;
    KMINT32 interlace;
    KMINT32 hsync_polarity;
    KMINT32 vsync_polarity;
    KMINT32 blank_polarity;
    KMINT32 blank;
    KMINT32 field_source;
    KMINT32 drive_sync;
    KMINT32 composite_on_hsync;
    KMINT32 master_hsync;
    KMINT32 master_vsync;
    KMINT32 unk_58;
    KMINT32 master_csync;
    KMINT32 second_field_only;
    KMINT32 unk_64;
    KMINT32 sync_lock;
    KMINT32 repeat_pixels; /* 1 shows each pixel twice, for 320-pixel lines */
    KMINT32 pixel_delay;
    KMINT32 vblank_in_line;
    KMINT32 vblank_out_line;
    KMINT32 unk_7c[29];
    /* where the picture starts: origin_y1 and origin_y2 give its first line
     * in each field, and origin_x its first clock on each line */
    KMINT32 origin_y1;
    KMINT32 origin_y2;
    KMINT32 origin_x;
};

void kmiDACControl(KMINT32 level, KMINT32 green_sync, KMINT32 power_down);

static void store_frame(struct frame_setup setup)
{
    kmiDeviceExtension.fb_clip_x =
        (setup.clip_x_min & 0x7ff) |
        ((setup.clip_x_max & 0x7ff) << CLIP_MAX_SHIFT);
    kmiDeviceExtension.fb_clip_y =
        (setup.clip_y_min & 0x7ff) |
        ((setup.clip_y_max & 0x7ff) << CLIP_MAX_SHIFT);
    kmiDeviceExtension.unk_2b4 = (setup.unk_48 & 15) |
                                 ((setup.unk_4c & 31) << 4) |
                                 ((setup.unk_50 & 15) << 9);
    kmiDeviceExtension.fb_width = setup.width;
    kmiDeviceExtension.fb_lines = setup.lines;
    if (kmiDeviceExtension.offset_y > 0) {
        kmiDeviceExtension.fb_read_size =
            (setup.width & 0x3ff) |
            (((setup.lines - kmiDeviceExtension.offset_y) & READ_LINES)
             << READ_LINES_SHIFT) |
            ((setup.modulus & 0x3ff) << 20);
    } else {
        kmiDeviceExtension.fb_read_size =
            (setup.width & 0x3ff) |
            ((setup.lines & READ_LINES) << READ_LINES_SHIFT) |
            ((setup.modulus & 0x3ff) << 20);
    }
    kmiDeviceExtension.y_coefficients =
        (setup.filter0 & 255) | ((setup.filter1 & 255) << 8);
    kmiDeviceExtension.scaler_control = (setup.vscale & 0xffff) |
                                        ((setup.hscale & 1) << 16) |
                                        ((setup.scaler_field & 1) << 18);
    kmiDeviceExtension.fb_write_stride = setup.stride & 0x1ff;
    kmiDeviceExtension.fb_write_control =
        (setup.write_format & 7) | ((setup.dither & 1) << 3) |
        ((setup.pad_value & 255) << 8) | ((setup.alpha_cutoff & 255) << 16);
    kmiDeviceExtension.fb_read_control =
        (setup.enable & 1) | ((setup.repeat_lines & 1) << 1) |
        ((setup.depth & 3) << 2) | ((setup.concat & 7) << 4) |
        ((setup.key_threshold & 255) << 8) | ((setup.strip_lines & 31) << 16) |
        ((setup.strip_buffer & 1) << 22) |
        ((setup.full_clock & 1) << FB_READ_FULL_CLOCK_SHIFT);
}

KMINT32 kmiFBControl(KMINT32 width, KMINT32 height, KMBPPMODE bpp,
                     KMINT32 interlace, KMBOOLEAN dither, KMBOOLEAN anti_alias)
{
#ifdef NONMATCHING
    /* the port zeroes setup, where the @bug below can leave vscale unset */
    struct frame_setup setup = {0};
#else
    struct frame_setup setup;
#endif
    const KMINT32 pixel_bits[6] = {16, 16, 16, 16, 24, 32};
    /* vscale by pal_ext_mode. pal_scale[n] is within 1 of VSCALE_ONE * 480 /
     * pal_heights[n], and pal_scale_double[n] of twice that */
    const KMINT32 pal_scale[5] = {0x3de, 0x3bf, 0x3a2, 0x387, 0x36d};
    const KMINT32 pal_scale_double[5] = {0x7bd, 0x780, 0x745, 0x70f, 0x6db};
    KMINT32 bits = pixel_bits[bpp];
    KMINT32 fields;
    KMINT32 extra_tiles;
    KMINT32 height_scale;
    KMINT32 width_scale;

    kmiDeviceExtension.display_width = width;
    kmiDeviceExtension.display_height = height;
    if (FLICKER_FREE) {
        kmiDeviceExtension.display_height =
            kmiDeviceExtension.display_height / 2;
    }
    if (anti_alias &&
        !(kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480)) {
        height_scale = 2;
    } else {
        height_scale = 1;
    }
    setup.enable = 1;
    setup.alpha_cutoff = 0;
    setup.pad_value = 0;
    setup.concat = 0;
    setup.key_threshold = 0;
    setup.strip_lines = 0;
    setup.strip_buffer = 0;
    if (kmiDeviceExtension.display_mode & KM_VGA) {
        setup.full_clock = 1;
        fields = 1;
        extra_tiles = 0;
    } else {
        setup.full_clock = 0;
        if (interlace == 1) {
            fields = 2;
            extra_tiles = 0;
        } else {
            fields = 1;
            extra_tiles = 1;
        }
    }
    switch (bits) {
    case 16:
        /* the final else takes bpp 2, which KMBPPMODE doesn't name and
         * pixel_bits gives 16 bits. no caller passes it: kmSetDisplayMode
         * refuses 2, and kmChangeDisplayFilterMode passes the bpp
         * kmSetDisplayMode kept */
        if (bpp == KM_DSPBPP_ARGB1555) {
            setup.write_format = WRITE_ARGB1555;
            setup.depth = READ_RGB555;
        } else if (bpp == KM_DSPBPP_RGB565) {
            setup.write_format = WRITE_RGB565;
            setup.depth = READ_RGB565;
        } else if (bpp == KM_DSPBPP_RGB555) {
            setup.write_format = WRITE_RGB555;
            setup.depth = READ_RGB555;
        } else {
            setup.write_format = WRITE_RGB565;
            setup.depth = READ_RGB565;
        }
        setup.dither = dither;
        break;
    case 24:
        setup.write_format = WRITE_RGB888;
        setup.depth = READ_RGB888;
        setup.dither = 0;
        break;
    case 32:
        setup.write_format = WRITE_ARGB8888;
        setup.depth = READ_RGB0888;
        setup.dither = 0;
        break;
    }
    setup.repeat_lines = 0;
    setup.interlace = interlace;
    setup.scaler_field = 0;
    setup.stride = width * bits / 64;
    setup.width = (width * bits / 32) - 1;
    if (interlace == 1) {
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            setup.lines = height / 2;
            setup.modulus = (width * bits / 32) + 1;
            kmiDeviceExtension.field_offset[0] = 0;
            kmiDeviceExtension.field_offset[1] = width * (bits / 8);
        } else {
            setup.lines = height;
            kmiDeviceExtension.field_offset[0] = 0;
            kmiDeviceExtension.field_offset[1] = width * (bits / 8);
            setup.modulus = 1;
        }
    } else if (kmiDeviceExtension.display_mode & KM_VGA) {
        setup.lines = height;
        kmiDeviceExtension.field_offset[0] = 0;
        kmiDeviceExtension.field_offset[1] = width * (bits / 8);
        setup.modulus = 1;
    } else if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
        setup.lines = height / 2;
        kmiDeviceExtension.field_offset[0] = 0;
        kmiDeviceExtension.field_offset[1] = width * (bits / 8);
        setup.modulus = (width * bits / 32) + 1;
    } else {
        setup.lines = height;
        kmiDeviceExtension.field_offset[0] = 0;
        kmiDeviceExtension.field_offset[1] = width * (bits / 8);
        setup.modulus = 1;
    }
    setup.lines--;
    if (anti_alias) {
        kmiDeviceExtension.ta_options |= OPTION_BY_COLUMNS;
        setup.hscale = 1;
        width_scale = 2;
        setup.lines--;
        if (kmiDeviceExtension.display_mode & KM_VGA) {
            setup.vscale = 0x401;
        } else {
            /* @bug a display mode that no case names, such as
             * KM_DSPMODE_PSEUDONONINTERLACE without KM_DSPMODE_HEIGHT_480,
             * leaves vscale unset */
            switch (kmiDeviceExtension.display_mode &
                    ~(KM_VGA | KM_PAL | KM_DSPMODE_WIDTH_640)) {
            case KM_DSPMODE_HEIGHT_EXT | KM_DSPMODE_INTERLACE |
                KM_DSPMODE_HEIGHT_480:
            case KM_DSPMODE_HEIGHT_EXT | KM_DSPMODE_PSEUDONONINTERLACE |
                KM_DSPMODE_HEIGHT_480:
            case KM_DSPMODE_INTERLACE | KM_DSPMODE_HEIGHT_480:
            case KM_DSPMODE_PSEUDONONINTERLACE | KM_DSPMODE_HEIGHT_480:
                if (EXTENDED_PAL) {
                    setup.vscale = pal_scale[kmiDeviceExtension.pal_ext_mode];
                } else {
                    setup.vscale = 0x401;
                }
                setup.modulus = (width * bits / 32) + 1;
                break;
            case KM_DSPMODE_HEIGHT_EXT | KM_DSPMODE_HEIGHT_480:
            case KM_DSPMODE_HEIGHT_EXT:
            case KM_DSPMODE_HEIGHT_EXT | KM_DSPMODE_INTERLACE:
            case KM_DSPMODE_HEIGHT_480:
            case 0:
            case KM_DSPMODE_INTERLACE:
                kmiDeviceExtension.field_offset[0] = 0;
                kmiDeviceExtension.field_offset[1] = 0;
                if (EXTENDED_PAL) {
                    setup.vscale =
                        pal_scale_double[kmiDeviceExtension.pal_ext_mode];
                } else {
                    setup.vscale = 0x800;
                }
                setup.modulus = 1;
                break;
            }
        }
    } else {
        setup.hscale = 0;
        if (FLICKER_FREE) {
            if (EXTENDED_PAL) {
                setup.vscale =
                    pal_scale_double[kmiDeviceExtension.pal_ext_mode];
            } else {
                setup.vscale = 0x800;
            }
            kmiDeviceExtension.field_offset[0] = 0;
            kmiDeviceExtension.field_offset[1] = 0;
            setup.modulus = 1;
            setup.lines--;
        } else if (kmiDeviceExtension.display_mode & KM_VGA) {
            setup.vscale = VSCALE_ONE;
        } else if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            if (EXTENDED_PAL) {
                setup.vscale = pal_scale[kmiDeviceExtension.pal_ext_mode];
            } else {
                setup.vscale = 0x401;
            }
            setup.lines--;
        } else if (EXTENDED_PAL) {
            setup.vscale = pal_scale[kmiDeviceExtension.pal_ext_mode];
            setup.lines--;
        } else {
            setup.vscale = VSCALE_ONE;
        }
        width_scale = 1;
    }
    setup.filter0 = 64;
    setup.filter1 = 128;
    kmiDeviceExtension.tiles_x = width / TILE_SIZE * width_scale;
    kmiDeviceExtension.tiles_y =
        (height * fields * height_scale / TILE_SIZE) + extra_tiles;
    if (kmiDeviceExtension.tiles_y > MOST_TILES_Y) {
        kmiDeviceExtension.tiles_y = MOST_TILES_Y;
    }
    setup.unk_4c = 9;
    setup.unk_48 = 6;
    if (bits == 16) {
        setup.unk_50 = 8;
    } else {
        setup.unk_50 = 11;
    }
    setup.clip_x_min = 0;
    setup.clip_x_max = width - 1;
    setup.clip_y_min = 0;
    if (FLICKER_FREE) {
        setup.clip_y_max = (height / 2) - 1;
    } else {
        setup.clip_y_max = height - 1;
    }
    store_frame(setup);
    kmiDeviceExtension.skip_lines = 0;
    kmiDeviceExtension.level_adjust = KM_LEVEL_ADJUST_NORMAL;
    return 0;
}

void kmiDACControl(KMINT32 level, KMINT32 green_sync, KMINT32 power_down)
{
}

/* record setup's register values in kmiDeviceExtension and write them to the
 * chip. the chip is left with frame buffer reads off and the picture
 * blanked */
static void write_signal(struct signal_setup setup)
{
    kmiDeviceExtension.origin_x = setup.origin_x;
    kmiDeviceExtension.origin_y1 = setup.origin_y1;
    kmiDeviceExtension.origin_y2 = setup.origin_y2;
    kmiDeviceExtension.sync_control =
        setup.master_hsync | (setup.master_vsync << 1) |
        (setup.master_csync << 2) | (setup.sync_lock << 3) |
        (setup.interlace << 4) | (setup.second_field_only << 5) |
        (setup.ntsc << 6) | (setup.pal << 7) | (setup.drive_sync << 8) |
        (setup.composite_on_hsync << 9);
    kmiDeviceExtension.hblank =
        (setup.hblank_start & 0x7ff) | ((setup.hblank_end & 0x7ff) << 16);
    kmiDeviceExtension.hblank_interrupt = (setup.hblank_start & 0x7ff) << 16;
    kmiDeviceExtension.sync_load =
        (setup.line_clocks & 0x7ff) | ((setup.lines & 0x7ff) << 16);
    kmiDeviceExtension.vblank =
        (setup.vblank_start & 0x7ff) | ((setup.vblank_end & 0x7ff) << 16);
    kmiDeviceExtension.vblank_interrupt =
        (setup.vblank_in_line & 0x7ff) |
        ((setup.vblank_out_line & 0x7ff) << 16);
    kmiDeviceExtension.sync_width = (setup.hsync_width & 127) |
                                    ((setup.vsync_width & 15) << 8) |
                                    ((setup.broad_width & 0x3ff) << 12) |
                                    ((setup.equalize_width & 127) << 22);
    kmiDeviceExtension.video_control =
        (setup.hsync_polarity & 1) | ((setup.vsync_polarity & 1) << 1) |
        ((setup.blank_polarity & 1) << 2) |
        ((setup.blank & 1) << VIDEO_BLANK_SHIFT) |
        ((setup.field_source & 15) << 4) | ((setup.repeat_pixels & 1) << 8) |
        ((setup.pixel_delay & 63) << 16);
    kmiDeviceExtension.video_start_x =
        kmiDeviceExtension.origin_x + kmiDeviceExtension.offset_x;
    kmiDeviceExtension.video_start_y =
        (kmiDeviceExtension.origin_y1 + kmiDeviceExtension.offset_y) |
        ((kmiDeviceExtension.origin_y2 + kmiDeviceExtension.offset_y)
         << SECOND_FIELD_SHIFT);
    /* wait for the scan line to leave 0 and return to 0. only a chip with
     * KMI_CAP_SYNC_STATUS reports the line */
    if (kmiDeviceExtension.no_wait_vsync != 1 &&
        (kmiDeviceExtension.capabilities & KMI_CAP_SYNC_STATUS)) {
        while (!(kmiReadRegister(SYNC_STATUS) & SCAN_LINE)) {
        }
        while (kmiReadRegister(SYNC_STATUS) & SCAN_LINE) {
        }
    }
    kmiVerifyWriteRegister(VIDEO_CONTROL,
                           kmiDeviceExtension.video_control | VIDEO_BLANK);
    if (kmiDeviceExtension.video_mode & KM_VGA) {
        kmiVerifyWriteRegister(FB_READ_CONTROL, FB_READ_FULL_CLOCK);
    } else {
        kmiVerifyWriteRegister(FB_READ_CONTROL, 0);
    }
    kmiVerifyWriteRegister(FB_READ_SIZE, 0);
    kmiVerifyWriteRegister(SYNC_CONTROL, kmiDeviceExtension.sync_control);
    kmiVerifyWriteRegister(SYNC_LOAD, kmiDeviceExtension.sync_load);
    kmiVerifyWriteRegister(VBLANK_INTERRUPT,
                           kmiDeviceExtension.vblank_interrupt);
    kmiVerifyWriteRegister(HBLANK, kmiDeviceExtension.hblank);
    kmiVerifyWriteRegister(VBLANK, kmiDeviceExtension.vblank);
    kmiVerifyWriteRegister(SYNC_WIDTH, kmiDeviceExtension.sync_width);
    kmiVerifyWriteRegister(VIDEO_START_X, kmiDeviceExtension.video_start_x);
    kmiVerifyWriteRegister(VIDEO_START_Y, kmiDeviceExtension.video_start_y);
    kmiVerifyWriteRegister(HBLANK_INTERRUPT,
                           kmiDeviceExtension.hblank_interrupt);
}

void kmiInitPAL(void)
{
    struct signal_setup setup;

    setup.line_clocks = 864 - 1;
    setup.hblank_end = 141;
    setup.hblank_start = 843;
    setup.hsync_width = 63;
    if (TWO_FIELDS) {
        setup.lines = 625 - 1;
    } else {
        setup.lines = 313 - 1;
    }
    /* both arms set the same values. extended PAL changes only origin_y1,
     * origin_y2 and picture_lines, below */
    if (EXTENDED_PAL) {
        if (TWO_FIELDS) {
            setup.vblank_end = 44;
            setup.vblank_start = 620;
        } else {
            setup.vblank_end = 22;
            setup.vblank_start = 308;
        }
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            setup.vblank_in_line = 308;
        } else {
            setup.vblank_in_line = 310;
        }
        setup.vblank_out_line = 21;
    } else {
        if (TWO_FIELDS) {
            setup.vblank_end = 44;
            setup.vblank_start = 620;
        } else {
            setup.vblank_end = 22;
            setup.vblank_start = 308;
        }
        if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
            setup.vblank_in_line = 308;
        } else {
            setup.vblank_in_line = 310;
        }
        setup.vblank_out_line = 21;
    }
    if (TWO_FIELDS) {
        setup.broad_width = 362;
        setup.equalize_width = 31;
        setup.vsync_width = 5;
    } else {
        setup.broad_width = 799;
        setup.equalize_width = 15;
        setup.vsync_width = 3;
    }
    if (TWO_FIELDS) {
        setup.interlace = 1;
    } else {
        setup.interlace = 0;
    }
    setup.hsync_polarity = 0;
    setup.vsync_polarity = 0;
    setup.blank_polarity = 0;
    setup.blank = 0;
    if (TWO_FIELDS) {
        setup.field_source = 0;
    } else {
        setup.field_source = 2;
    }
    if (kmiDeviceExtension.core == 6) {
        setup.pixel_delay = 22;
    } else {
        setup.pixel_delay = 63;
    }
    if (kmiDeviceExtension.display_mode & KM_DSPMODE_WIDTH_640) {
        setup.repeat_pixels = 0;
    } else {
        setup.repeat_pixels = 1;
    }
    setup.ntsc = 0;
    setup.pal = 1;
    setup.drive_sync = 1;
    setup.composite_on_hsync = 0;
    setup.master_hsync = 0;
    setup.master_vsync = 0;
    setup.unk_58 = 0;
    setup.master_csync = 0;
    setup.sync_lock = 0;
    setup.second_field_only = 0;
    setup.unk_64 = 240;
    setup.origin_x = 174;
    if (EXTENDED_PAL) {
        const KMINT32 top[5] = {42, 38, 34, 30, 26};
        setup.origin_y2 = top[kmiDeviceExtension.pal_ext_mode];
        if (TWO_FIELDS) {
            setup.origin_y1 = setup.origin_y2 - 1;
        } else {
            setup.origin_y1 = setup.origin_y2;
        }
        kmiDeviceExtension.picture_lines =
            kmiDeviceExtension.pal_heights[kmiDeviceExtension.pal_ext_mode] / 2;
    } else {
        if (TWO_FIELDS) {
            setup.origin_y1 = 45;
            setup.origin_y2 = 46;
        } else {
            setup.origin_y1 = 46;
            setup.origin_y2 = 46;
        }
        kmiDeviceExtension.picture_lines = 240;
    }
    kmiDeviceExtension.picture_end =
        (setup.vblank_end / 2) + kmiDeviceExtension.picture_lines;
    kmiDeviceExtension.picture_start = setup.vblank_end;
    write_signal(setup);
}

void kmiInitNTSC(void)
{
    struct signal_setup setup;

    setup.line_clocks = 858 - 1;
    if (TWO_FIELDS) {
        setup.lines = 525 - 1;
    } else {
        setup.lines = 263 - 1;
    }
    setup.hblank_end = 126;
    setup.hblank_start = 837;
    if (TWO_FIELDS) {
        setup.vblank_end = 36;
        setup.vblank_start = 516;
    } else {
        setup.vblank_end = 18;
        setup.vblank_start = 258;
    }
    setup.hsync_width = 63;
    if (kmiDeviceExtension.display_mode & KM_DSPMODE_HEIGHT_480) {
        setup.vblank_in_line = 260;
        setup.vblank_out_line = 21;
    } else {
        setup.vblank_in_line = 258;
        setup.vblank_out_line = 21;
    }
    if (TWO_FIELDS) {
        setup.vsync_width = 6;
    } else {
        setup.vsync_width = 3;
    }
    if (TWO_FIELDS) {
        setup.broad_width = 364;
    } else {
        setup.broad_width = 793;
    }
    if (TWO_FIELDS) {
        setup.equalize_width = 31;
    } else {
        setup.equalize_width = 15;
    }
    setup.ntsc = 1;
    setup.pal = 0;
    if (TWO_FIELDS) {
        setup.interlace = 1;
    } else {
        setup.interlace = 0;
    }
    setup.hsync_polarity = 0;
    setup.vsync_polarity = 0;
    setup.blank_polarity = 0;
    setup.blank = 0;
    setup.field_source = 0;
    if (kmiDeviceExtension.core == 6) {
        setup.pixel_delay = 22;
    } else {
        setup.pixel_delay = 31;
    }
    if (kmiDeviceExtension.display_mode & KM_DSPMODE_WIDTH_640) {
        setup.repeat_pixels = 0;
    } else {
        setup.repeat_pixels = 1;
    }
    setup.drive_sync = 1;
    setup.composite_on_hsync = 0;
    setup.master_hsync = 0;
    setup.master_vsync = 0;
    setup.unk_58 = 0;
    setup.master_csync = 0;
    setup.sync_lock = 0;
    setup.origin_x = 164;
    setup.unk_64 = 480;
    setup.second_field_only = 0;
    if (TWO_FIELDS) {
        setup.origin_y1 = 18;
        setup.origin_y2 = 18;
    } else {
        setup.origin_y1 = 17;
        setup.origin_y2 = 18;
    }
    kmiDeviceExtension.picture_lines = 240;
    kmiDeviceExtension.picture_end =
        (setup.vblank_end / 2) + kmiDeviceExtension.picture_lines;
    kmiDeviceExtension.picture_start = setup.vblank_end;
    write_signal(setup);
}

void kmiInitVGA(void)
{
    struct signal_setup setup;

    setup.line_clocks = 858 - 1;
    setup.lines = 525 - 1;
    setup.hblank_end = 126;
    setup.hblank_start = 837;
    setup.vblank_end = 40;
    setup.vblank_start = 520;
    setup.hsync_width = 63;
    setup.vsync_width = 3;
    setup.broad_width = 793;
    setup.equalize_width = 15;
    setup.vblank_in_line = 520;
    setup.vblank_out_line = 21;
    setup.hsync_polarity = 0;
    setup.vsync_polarity = 0;
    setup.blank_polarity = 0;
    setup.blank = 0;
    setup.field_source = 0;
    if (kmiDeviceExtension.core == 6) {
        setup.pixel_delay = 22;
    } else {
        setup.pixel_delay = 31;
    }
    setup.repeat_pixels = 0;
    setup.ntsc = 0;
    setup.pal = 0;
    setup.interlace = 0;
    setup.drive_sync = 1;
    setup.composite_on_hsync = 0;
    setup.master_hsync = 0;
    setup.master_vsync = 0;
    setup.unk_58 = 0;
    setup.master_csync = 0;
    setup.sync_lock = 0;
    setup.second_field_only = 0;
    setup.unk_64 = 480;
    /* the first three stores below are dead. the three after them replace
     * origin_x, origin_y1 and origin_y2 before write_signal reads setup */
    setup.origin_x = 144;
    setup.origin_y1 = 35;
    setup.origin_y2 = 35;
    setup.origin_x = 168;
    setup.origin_y1 = 40;
    setup.origin_y2 = 40;
    kmiDeviceExtension.picture_lines = 480;
    kmiDeviceExtension.picture_end =
        setup.vblank_end + kmiDeviceExtension.picture_lines;
    kmiDeviceExtension.picture_start = setup.vblank_end;
    write_signal(setup);
}

KMINT32 kmiEnableVSyncInterrupt(KMBOOLEAN enable)
{
    return TRUE;
}

KMINT32 kmiEnableHSyncInterrupt(KMBOOLEAN enable)
{
    return TRUE;
}
