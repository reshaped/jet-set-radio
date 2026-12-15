#include "save/backup.h"
#include "save/metadata.h"
#include "save/settings.h"
#ifdef NONMATCHING
#include <string.h>
#endif
#ifdef DREAMCAST
#include "preferences.h"
/* on the Dreamcast, the port's preferences follow the settings in the system
 * file. PREFERENCE_BYTES must keep the file within SYSTEM_BLOCKS blocks */
enum { SYSTEM_BYTES = sizeof(GameSettings) + PREFERENCE_BYTES };
#else
enum { SYSTEM_BYTES = sizeof(GameSettings) };
#endif

void *make_system(void)
{
#ifdef NONMATCHING
    unsigned char *data = encode_settings();
#ifdef DREAMCAST
    port_store_preferences(data + sizeof(GameSettings));
#endif
    if (!build_save_image(SAVE_SYSTEM, data, SYSTEM_BYTES)) {
        return 0;
    }
#else
    build_save_image(SAVE_SYSTEM, encode_settings(), sizeof(GameSettings));
#endif
    return save_work.image;
}

int system_size(void)
{
    return VMU_HEADER + ICON_BYTES + SYSTEM_BYTES;
}

#ifdef NONMATCHING
int load_system(const unsigned char *data, unsigned size)
{
    GameSettings decoded;
    if (!data || size < sizeof(decoded)) {
        return 0;
    }
    memcpy(&decoded, data, sizeof(decoded));
    decode_settings(&decoded);
    if (decoded.signature != SETTINGS_SIGNATURE) {
        return 0;
    }
#ifdef JGR_JP
    if (!decoded.network_data[0]) {
        memcpy(decoded.network_data, game_settings.network_data,
               sizeof(decoded.network_data));
    }
#endif
    game_settings = decoded;
#ifdef DREAMCAST
    port_load_preferences(data + sizeof(decoded), size - sizeof(decoded));
#endif
    return 1;
}
#endif

void *make_small(void)
{
#ifdef NONMATCHING
    if (!build_save_image(SAVE_SMALL, save_work.graffiti[GRAFFITI_SMALL],
                          save_work.sizes[GRAFFITI_SMALL])) {
        return 0;
    }
#else
    build_save_image(SAVE_SMALL, save_work.graffiti[GRAFFITI_SMALL],
                     save_work.sizes[GRAFFITI_SMALL]);
#endif
    return save_work.image;
}

int small_size(void)
{
#ifdef NONMATCHING
    int sz = save_work.sizes[GRAFFITI_SMALL];
    if (sz <= 0 ||
        (unsigned)sz > sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) {
        return -1;
    }
#endif
    return save_work.sizes[GRAFFITI_SMALL] + VMU_HEADER + ICON_BYTES;
}

void *make_large(void)
{
#ifdef NONMATCHING
    if (!build_save_image(SAVE_LARGE, save_work.graffiti[GRAFFITI_LARGE],
                          save_work.sizes[GRAFFITI_LARGE])) {
        return 0;
    }
#else
    build_save_image(SAVE_LARGE, save_work.graffiti[GRAFFITI_LARGE],
                     save_work.sizes[GRAFFITI_LARGE]);
#endif
    return save_work.image;
}

int large_size(void)
{
#ifdef NONMATCHING
    int sz = save_work.sizes[GRAFFITI_LARGE];
    if (sz <= 0 ||
        (unsigned)sz > sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) {
        return -1;
    }
#endif
    return save_work.sizes[GRAFFITI_LARGE] + VMU_HEADER + ICON_BYTES;
}

void *make_xlarge(void)
{
#ifdef NONMATCHING
    if (!build_save_image(SAVE_XLARGE, save_work.graffiti[GRAFFITI_XLARGE],
                          save_work.sizes[GRAFFITI_XLARGE])) {
        return 0;
    }
#else
    build_save_image(SAVE_XLARGE, save_work.graffiti[GRAFFITI_XLARGE],
                     save_work.sizes[GRAFFITI_XLARGE]);
#endif
    return save_work.image;
}

int xlarge_size(void)
{
#ifdef NONMATCHING
    int sz = save_work.sizes[GRAFFITI_XLARGE];
    if (sz <= 0 ||
        (unsigned)sz > sizeof(save_work.image) - VMU_HEADER - ICON_BYTES) {
        return -1;
    }
#endif
    return save_work.sizes[GRAFFITI_XLARGE] + VMU_HEADER + ICON_BYTES;
}
