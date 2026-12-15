#include <assert.h>
#include <string.h>
#include "port.h"
#include "preferences.h"
#include "save/metadata.h"
#include "save/settings.h"
#include "save/card.h"

Presentation presentation;
unsigned char save_buffer[sizeof(GameSettings) + PREFERENCE_BYTES];
unsigned short system_palette[16], small_palette[16], large_palette[16],
    xlarge_palette[16];
IconPixels system_icon, small_icon, large_icon, xlarge_icon;

char *__strcpy(char *dst, const char *src)
{
    return strcpy(dst, src);
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}

/* build the system file with wide and smooth as given. return its payload,
 * the settings and then the preferences */
static unsigned char *save_system(unsigned wide, unsigned smooth)
{
    void *payload;
    unsigned size;
    presentation.wide = wide;
    presentation.smooth = smooth;
    presentation.page = READOUT_CACHE;
    unsigned char *image = make_system();
    assert(image &&
           system_size() == VMU_HEADER + ICON_BYTES + sizeof(save_buffer));
    assert((system_size() + VMU_BLOCK - 1) / VMU_BLOCK == SYSTEM_BLOCKS);
    assert(validate_backup_payload(image, SYSTEM_BLOCKS * VMU_BLOCK,
                                   sizeof(GameSettings), &payload, &size));
    assert(size == sizeof(save_buffer));
    return payload;
}

int main(void)
{
    void *payload;
    unsigned size;
    assert(sizeof(GameSettings) == 1008);
#ifdef JGR_JP
    assert(!strcmp(system_files->filename, "JETSETDX_SYS"));
    assert(game_settings.signature == 0x01312d65);
#elif defined(JGR_EU)
    assert(!strcmp(system_files->filename, "JETSET___SYS"));
    assert(game_settings.signature == 0x00a96716);
#else
    assert(!strcmp(system_files->filename, "JETGRIND_SYS"));
    assert(game_settings.signature == 0x018da67f);
#endif
    for (int i = 0; i < 4; i++) {
        game_settings.progress[5] = 1;
        unsigned char *data = save_system(i & 1, i >> 1);
        game_settings.progress[5] = 0;
        presentation = (Presentation){0};
        assert(load_system(data, sizeof(save_buffer)));
        assert(game_settings.progress[5] == 1);
        assert(presentation.wide == (i & 1));
        assert(presentation.smooth == (i >> 1));
        assert(presentation.page == READOUT_OFF);
        /* the file's checksum covers the preferences too */
        data[sizeof(save_buffer) - 1] ^= 1;
        assert(!validate_backup_payload(save_work.image,
                                        SYSTEM_BLOCKS * VMU_BLOCK,
                                        sizeof(GameSettings), &payload, &size));
    }

    /* a system file as the original program writes it ends at the
     * settings. it loads with wide and smooth off */
    save_system(1, 1);
    assert(
        build_save_image(SAVE_SYSTEM, encode_settings(), sizeof(GameSettings)));
    assert(validate_backup_payload(save_work.image, SYSTEM_BLOCKS * VMU_BLOCK,
                                   sizeof(GameSettings), &payload, &size));
    assert(size == sizeof(GameSettings));
#ifdef JGR_JP
    /* a file with empty network data keeps the live copy's */
    game_settings.network_data[0] = 5;
#endif
    assert(load_system(payload, size));
    assert(!presentation.wide && !presentation.smooth);
#ifdef JGR_JP
    assert(game_settings.network_data[0] == 5);
#endif

    /* a file shorter than the settings fails. one whose preferences have
     * another version, in their third byte, loads with them off */
    unsigned char *data = save_system(1, 1);
    assert(!load_system(data, sizeof(GameSettings) - 1));
    data[sizeof(GameSettings) + 2]++;
    assert(load_system(data, sizeof(save_buffer)));
    assert(!presentation.wide && !presentation.smooth);
    /* the settings end in the displacements that undo their byte swaps. a
     * zero one makes decode_settings zero the signature, so the file fails
     * and leaves the preferences off */
    data = save_system(1, 1);
    presentation = (Presentation){0};
    data[SETTINGS_BYTES] = 0;
    assert(!load_system(data, sizeof(save_buffer)));
    assert(!presentation.wide && !presentation.smooth);

    /* a file with a wrong signature fails, and changes neither the live
     * settings nor the preferences */
    game_settings.signature ^= 1;
    data = save_system(1, 1);
    game_settings.signature = SETTINGS_SIGNATURE;
    presentation = (Presentation){0};
    assert(!load_system(data, sizeof(save_buffer)));
    assert(game_settings.signature == SETTINGS_SIGNATURE);
    assert(!presentation.wide && !presentation.smooth);

    /* a shortcut used since boot takes precedence over any file, even one
     * without preferences */
    data = save_system(1, 1);
    presentation = (Presentation){0};
    port_choose_wide();
    assert(load_system(data, sizeof(save_buffer)));
    assert(!presentation.wide && presentation.smooth);
    port_choose_smooth();
    assert(load_system(data, sizeof(GameSettings)));
    assert(!presentation.wide && presentation.smooth);
    return 0;
}
