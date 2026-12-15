#include <assert.h>
#include <stddef.h>
#include <string.h>
#include "save/backup.h"
#include "save/settings.h"

unsigned char save_buffer[sizeof(GameSettings)];
static unsigned seed;

int rand(void)
{
    seed = seed * 1103515245U + 12345U;
    return (seed >> 16) & 32767;
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}

int main(void)
{
    unsigned char *bytes = (unsigned char *)&game_settings;
    unsigned char expected[SETTINGS_BYTES];
    unsigned pass, i;
    GameSettings decoded;
    unsigned char *result = (unsigned char *)&decoded;
    assert(sizeof(GameSettings) == SETTINGS_BYTES + SHUFFLE_BYTES);
    assert(offsetof(GameSettings, progress) == 0x33b);
    assert(offsetof(GameSettings, vibration_disabled) == 0x35d);
    assert(offsetof(GameSettings, network_data) == 0x35e);
    assert(offsetof(GameSettings, shuffle) == SETTINGS_BYTES);

    for (pass = 0; pass < 128; ++pass) {
        for (i = 0; i < SETTINGS_BYTES; ++i) {
            bytes[i] = rand() & 255;
        }
        memcpy(expected, bytes, sizeof(expected));
        assert(encode_settings() == save_buffer);
        assert(memcmp(save_buffer, expected, sizeof(expected)) != 0);
        for (i = 0; i < SHUFFLE_BYTES; ++i) {
            assert(save_buffer[SETTINGS_BYTES + i]);
        }
        memcpy(&decoded, save_buffer, sizeof(decoded));
        decode_settings(&decoded);
        assert(!memcmp(result, expected, sizeof(expected)));
        assert(!memcmp(result + SETTINGS_BYTES, save_buffer + SETTINGS_BYTES,
                       SHUFFLE_BYTES));
    }
    for (i = 0; i < SHUFFLE_BYTES; ++i) {
        encode_settings();
        save_buffer[SETTINGS_BYTES + i] = 0;
        memcpy(&decoded, save_buffer, sizeof(decoded));
        decode_settings(&decoded);
        assert(!memcmp(result, "\0\0\0\0", 4));
        assert(!memcmp(result + 4, save_buffer + 4, sizeof(decoded) - 4));
    }
    return 0;
}
