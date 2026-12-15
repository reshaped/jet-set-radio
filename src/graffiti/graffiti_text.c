#pragma opt_common_subs off
#include "sound/music.h"
#include "graffiti/graffiti_menu.h"

enum { GRAFFITI_SINGLE_BYTE = 1, GRAFFITI_FULL_WIDTH, GRAFFITI_KANA };

void destroy_graffiti_menu(Task *task)
{
    release_demo_textures(TEXTURE_ALL);
}

void decode_graffiti_text(unsigned char *out, unsigned char *src, int size)
{
#ifdef NONMATCHING
    int i, out_pos = 0;
    for (i = 0; i < size / 2; ++i) {
        unsigned char index = src[2 * i + 1];
        switch (src[2 * i]) {
        case GRAFFITI_SINGLE_BYTE:
            out[out_pos++] = graffiti_single_byte[index];
            break;
        case GRAFFITI_FULL_WIDTH:
            out[out_pos++] = (unsigned char)(graffiti_full_width[index] >> 8);
            out[out_pos++] = (unsigned char)(graffiti_full_width[index] & 0xff);
            break;
        case GRAFFITI_KANA:
            out[out_pos++] = (unsigned char)(graffiti_kana[index] >> 8);
            out[out_pos++] = (unsigned char)(graffiti_kana[index] & 0xff);
            break;
        }
    }
    out[out_pos] = 0;
#else
    int i;
    /* @bug pair i goes to out[2 * i] if it is two bytes, and to out[i] if it
     * is one. the terminator goes to out[size] either way. a text with
     * single-byte pairs keeps bytes that out held before */
    for (i = 0; i < size / 2; ++i) {
        unsigned char index = src[2 * i + 1];
        switch (src[2 * i]) {
        case GRAFFITI_SINGLE_BYTE:
            out[i] = graffiti_single_byte[index];
            break;
        case GRAFFITI_FULL_WIDTH:
            out[2 * i] = graffiti_full_width[index] >> 8;
            out[2 * i + 1] = graffiti_full_width[index] << 8 >> 8;
            break;
        case GRAFFITI_KANA:
            out[2 * i] = graffiti_kana[index] >> 8;
            out[2 * i + 1] = graffiti_kana[index] << 8 >> 8;
            break;
        }
    }
    out[size] = 0;
#endif
}

void check_graffiti_drive(GraffitiMenu *menu)
{
    int ready = buIsReady(0);
    if (menu->drive_ready != ready) {
        menu->save_counts[0] = 0;
        menu->save_counts[1] = 0;
        menu->save_counts[2] = 0;
        menu->dreamkey_count = 0;
        init_graffiti_menu(menu);
        menu->drive_ready = ready;
        select_graffiti_music();
    }
}
