#include "archives/buffers.h"
#include "save/settings.h"
#include "save/backup.h"
#include "draw/texture_buffer.h"
#include "task/pool.h"
#include "system/member_offset.h"
#include "game.h"

#ifdef JGR_SETTINGS_TEXTURE
/* the settings texture's global index */
#define SETTINGS_INDEX 0xf0000000
/* the texture is SETTINGS_TEXTURE_SIDE pixels square, 2 bytes to a pixel.
 * its first sizeof(GameSettings) bytes hold game_settings. a buffer for it
 * takes SETTINGS_TEXTURE_BYTES: the pixels, then 52 bytes the texture doesn't
 * use */
enum {
    SETTINGS_TEXTURE_SIDE = 32,
    SETTINGS_TEXTURE_BYTES =
        SETTINGS_TEXTURE_SIDE * SETTINGS_TEXTURE_SIDE * 2 + 52
};

int njReadTextureNumG(unsigned index, void *pixels);
int njReLoadTextureNumG(unsigned index, void *pixels, unsigned attributes,
                        unsigned lod);

int settings_loaded = 0;
static void *settings_pixels;
static TextureName settings_name;
static TextureList settings_list = {&settings_name, 1};

void init_settings_texture(void)
{
    TextureInfo info;
    void *pixels;
    if (settings_loaded) {
        pixels = save_buffer;
        clear_bytes(pixels, SETTINGS_TEXTURE_BYTES);
        if (njReLoadTextureNumG(SETTINGS_INDEX, save_buffer, TEXTURE_MEMORY,
                                0) < 0) {
            exit_requested = 1;
        }
    } else {
        settings_loaded = 1;
        pixels = save_buffer;
        clear_bytes(pixels, SETTINGS_TEXTURE_BYTES);
        njSetTextureInfo(&info, (unsigned short *)save_buffer, RECTANGLE_RGB565,
                         SETTINGS_TEXTURE_SIDE, SETTINGS_TEXTURE_SIDE);
        njSetTextureName(&settings_name, &info, SETTINGS_INDEX,
                         TEXTURE_MEMORY | TEXTURE_GLOBAL_INDEX);
        if (njLoadTexture(&settings_list) < 0) {
            exit_requested = 1;
        }
    }
}

void read_settings_texture(void)
{
    float balance = game_settings.sound_balance;
#ifdef JGR_JP
    unsigned long offset = MEMBER_OFFSET(GameSettings, sound_mode);
    unsigned char mode =
        *(unsigned char *)(offset + (unsigned long)&game_settings);
#endif
    settings_pixels = syMalloc(SETTINGS_TEXTURE_BYTES);
    if (njReadTextureNumG(SETTINGS_INDEX, settings_pixels) < 0) {
        exit_requested = 1;
        syFree(settings_pixels);
        return;
    }
    njMemCopy(&game_settings, settings_pixels, sizeof(GameSettings));
    game_settings.sound_balance = balance;
#ifdef JGR_JP
    game_settings.sound_mode = mode;
#endif
}

void write_settings_texture(void)
{
    njMemCopy(settings_pixels, &game_settings, sizeof(GameSettings));
    if (njReLoadTextureNumG(SETTINGS_INDEX, settings_pixels, TEXTURE_MEMORY,
                            0) < 0) {
        exit_requested = 1;
    }
    syFree(settings_pixels);
}
#endif
