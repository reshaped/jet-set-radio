#include "player/skater.h"
#include "save/scene.h"
#include "save/settings.h"
#include "task/pool.h"
#include "sound/sound.h"

void destroy_load(SaveTask *save)
{
#ifdef NONMATCHING
    release_load_transfer_buffers();
#endif
#ifdef JGR_SETTINGS_TEXTURE
    read_settings_texture();
#endif
    game_settings.sound_mode = saved_sound_mode;
    if (game_settings.completion[DISTRICT_SHIBUYA] == 100) {
        game_settings.characters[SKATER_LOVE_SHOCKERS] = SKATER_AVAILABLE;
    }
    if (game_settings.completion[DISTRICT_KOGANE] == 100) {
        game_settings.characters[SKATER_POISON_JAM] = SKATER_AVAILABLE;
    }
    if (game_settings.completion[DISTRICT_BENTEN] == 100) {
        game_settings.characters[SKATER_NOISE_TANKS] = SKATER_AVAILABLE;
    }
    clear_graffiti();
    /* sound_balance runs from 0 to 1. 16.0F is the last preset,
     * SOUND_PRESETS - 1, as a float */
    set_sound_preset((int)(game_settings.sound_balance * 16.0F));
#ifdef JGR_SETTINGS_TEXTURE
    write_settings_texture();
#endif
}

#ifndef NONMATCHING
int read_save_files(char *data, SaveFile *file)
{
    int size;
    char *in = data;
    while (file->size && file->make) {
        size = file->size();
        njMemCopy(file->make(), in, size);
        in += size;
        file++;
    }
    return 1;
}
#endif

void *start_save(int drive, SaveFile *file, int *result)
{
#ifdef NONMATCHING
    int total;
    unsigned size;
    unsigned alloc_size;
    char *data;
    int blocks;
    if (!result) {
        return 0;
    }
    total = save_file_size(file);
    if (total <= 0 || (unsigned)total > sizeof(save_work.image)) {
        *result = -1;
        return 0;
    }
    size = (unsigned)total;
    blocks = (int)((size + VMU_BLOCK - 1) / VMU_BLOCK);
    if (blocks <= 0 || (unsigned)blocks > sizeof(save_work.image) / VMU_BLOCK) {
        *result = -1;
        return 0;
    }
    alloc_size = (unsigned)blocks * VMU_BLOCK;
    data = syMalloc(alloc_size);
    if (!data) {
        *result = -1;
        return 0;
    }
    if (alloc_size > size) {
        clear_bytes(data + size, alloc_size - size);
    }
    if (!write_save_files(data, file, size)) {
        syFree(data);
        *result = -1;
        return 0;
    }
    *result = write_card(drive, file->filename, data, blocks, 1);
    if (*result != 0) {
        syFree(data);
        return 0;
    }
    return data;
#else
    unsigned size = save_file_size(file);
    char *data;
    int blocks;
    if (!size) {
        return 0;
    }
    /* @bug data holds size bytes, but write_card writes blocks whole blocks
     * of it. the system file's header, icon and settings take 1648 bytes, so
     * write_card writes 4 blocks, 2048 bytes. the file ends with the 400 bytes
     * that follow the allocation */
    data = syMalloc(size);
    write_save_files(data, file);
    blocks = size / VMU_BLOCK;
    if (size % VMU_BLOCK) {
        ++blocks;
    }
    *result = write_card(drive, file->filename, data, blocks, 1);
    return data;
#endif
}
